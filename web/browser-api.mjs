import createModule from "./todo.mjs";

const storageKey = "todo-c:commands:v1";

export async function createBrowserApi(storageStatus) {
  let result;
  const module = await createModule({
    print: (line) => { result = JSON.parse(line); },
  });

  function run(command) {
    result = undefined;
    module.ccall("akses_daftar", null, ["string"], [command ?? null]);
    if (!result) throw new Error("Modul C tidak menghasilkan status.");
    return result;
  }

  function reset() {
    if (!module._mulai_daftar()) throw new Error("Daftar tugas gagal disiapkan.");
  }

  reset();
  let commands = [];
  let stored = null;
  try {
    stored = localStorage.getItem(storageKey);
    const saved = stored === null ? [] : JSON.parse(stored);
    if (!Array.isArray(saved) || saved.some((command) =>
      typeof command !== "string" || command.length > 1100 || command.includes("\0") || run(command).pesan
    )) {
      throw new Error("Simpanan tidak valid.");
    }
    commands = saved;
  } catch {
    reset();
    storageStatus.textContent = "Simpanan sebelumnya gagal dibuka. Daftar dimulai dari data contoh.";
  }

  return (command) => {
    if (command?.includes("\0")) {
      return { ...run(), pesan: "Nama mengandung karakter yang tidak valid." };
    }
    if (command) {
      try {
        if (localStorage.getItem(storageKey) !== stored) {
          return { ...run(), pesan: "Daftar berubah di tab lain. Muat ulang halaman." };
        }
      } catch {
        storageStatus.textContent = "Penyimpanan browser tidak tersedia.";
      }
    }
    const data = run(command);
    if (command && !data.pesan) {
      commands.push(command);
      try {
        const next = JSON.stringify(commands);
        localStorage.setItem(storageKey, next);
        stored = next;
        storageStatus.textContent = "";
      } catch {
        storageStatus.textContent = "Perubahan belum tersimpan di browser.";
      }
    }
    return data;
  };
}
