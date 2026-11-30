#ifndef DAFTAR_TUGAS_SERVER_H
#define DAFTAR_TUGAS_SERVER_H

#include <stdio.h>

int jalankan_server(int argc, char **argv, void *data,
                   void (*api)(FILE *output, void *data, char *perintah));

#endif
