const categories = document.querySelector("#categories");
const categoryTemplate = document.querySelector("#category-template");
const taskTemplate = document.querySelector("#task-template");
const addCategory = document.querySelector("#add-category");
const status = document.querySelector("#status");
const editor = document.querySelector("#editor");
const form = document.querySelector("#editor-form");
const nameInput = document.querySelector("#name");
const editorError = document.querySelector("#editor-error");
const submit = form.querySelector('[type="submit"]');
let state;
let editing;
let opener;
let busy = false;
const browserMode = document.querySelector('meta[name="todo-runtime"]');
const browserApi = browserMode ? import("./browser-api.mjs").then(
  ({ createBrowserApi }) => createBrowserApi(document.querySelector("#storage-status"))
) : null;

async function request(action) {
  const command = action &&
    `${action.aksi} ${action.versi} ${action.kategori ?? 0} ${action.tugas ?? 0}|${action.nama ?? ""}`;
  let data;
  if (browserApi) {
    data = (await browserApi)(command);
  } else {
    const response = await fetch("/api/daftar", action && {
      method: "POST",
      headers: { "Content-Type": "application/x-todo" },
      body: command,
    });
    data = await response.json();
    if (!response.ok) return data.pesan;
  }
  state = data;
  render();
  return data.pesan;
}

function openEditor(button, category = 0) {
  opener = button;
  editing = { aksi: category ? "T" : "K", kategori: category, versi: state.versi };
  document.querySelector("#editor-title").textContent = category ? "Tambah tugas" : "Tambah kategori";
  nameInput.labels[0].textContent = category ? "Nama tugas" : "Nama kategori";
  form.reset();
  editorError.textContent = "";
  editor.showModal();
}

async function change(action, errorTarget, afterSuccess) {
  if (busy) return;
  busy = true;
  submit.disabled = true;
  status.textContent = "";
  errorTarget.textContent = "";
  try {
    const message = await request(action);
    if (message) {
      errorTarget.textContent = message;
      if (editing && message.startsWith("Daftar baru saja berubah")) editor.close();
      if (!editor.open) status.textContent = message;
    } else {
      afterSuccess?.();
    }
  } catch {
    errorTarget.textContent = browserMode
      ? "Daftar tugas gagal diperbarui. Coba lagi."
      : "Server tidak dapat dihubungi. Coba lagi.";
    if (!editor.open && state) render();
  } finally {
    busy = false;
    submit.disabled = false;
  }
}

function render() {
  document.querySelector("#percentage").textContent = state.persen + "%";
  document.querySelector("#progress").value = state.persen;
  document.querySelector("#count").textContent = `${state.selesai} dari ${state.total} tugas selesai`;
  addCategory.disabled = false;
  const list = document.createDocumentFragment();
  state.kategori.forEach((category, index) => {
    const section = categoryTemplate.content.cloneNode(true);
    const categoryNumber = index + 1;
    section.querySelector("h2").textContent = category.nama;
    section.querySelector(".category-count").textContent = `${category.selesai} dari ${category.total} selesai`;
    const addTask = section.querySelector(".add-task");
    addTask.dataset.category = categoryNumber;
    addTask.addEventListener("click", () => openEditor(addTask, categoryNumber));
    section.querySelector(".empty").hidden = category.tugas.length > 0;
    const tasks = section.querySelector(".tasks");

    category.tugas.forEach((task, taskIndex) => {
      const row = taskTemplate.content.cloneNode(true);
      const box = row.querySelector("input");
      const remove = row.querySelector(".remove");
      const target = { kategori: categoryNumber, tugas: taskIndex + 1, versi: state.versi };
      const focusKey = `${categoryNumber}-${taskIndex}`;
      box.dataset.task = focusKey;
      box.checked = task.selesai;
      row.querySelector("span").textContent = task.nama;
      box.addEventListener("change", () => {
        box.checked = task.selesai;
        change({ ...target, aksi: "C" }, status, () => {
          categories.querySelector(`[data-task="${focusKey}"]`)?.focus();
        });
      });
      remove.setAttribute("aria-label", "Hapus " + task.nama);
      remove.addEventListener("click", () => {
        change({ ...target, aksi: "H" }, status, () => {
          categories.querySelector(`[data-task="${focusKey}"]`)?.focus();
          if (document.activeElement === document.body) {
            categories.querySelector(`[data-category="${categoryNumber}"]`)?.focus();
          }
          status.textContent = "Tugas dihapus.";
        });
      });
      tasks.append(row);
    });
    list.append(section);
  });
  categories.replaceChildren(list);
}

addCategory.addEventListener("click", () => openEditor(addCategory));
document.querySelector("#cancel").addEventListener("click", () => {
  if (!busy) editor.close();
});
editor.addEventListener("cancel", (event) => {
  if (busy) event.preventDefault();
});
editor.addEventListener("close", () => {
  const category = opener.dataset.category;
  const button = category && categories.querySelector(`[data-category="${category}"]`);
  (button || addCategory).focus();
  editing = undefined;
});
form.addEventListener("submit", (event) => {
  event.preventDefault();
  change({ ...editing, nama: nameInput.value }, editorError, () => {
    editor.close();
    status.textContent = editing.kategori ? "Tugas ditambahkan." : "Kategori ditambahkan.";
  });
});

request().then((message) => {
  if (message) throw new Error(message);
}).catch(() => {
  document.querySelector("#count").textContent = "Daftar belum tersedia.";
  status.textContent = browserMode ? "Modul C gagal dimuat. Muat ulang halaman." : "Server tidak dapat dihubungi. Muat ulang halaman untuk mencoba lagi.";
});
