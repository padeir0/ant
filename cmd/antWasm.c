/*
MIT License
Copyright 2025 Artur Iure Vianna Fernandes
See the LICENSE file for more information.
*/
#include "../src/antWeb.h"
#include <emscripten/emscripten.h>
static AntWeb g_antWeb_session;
EMSCRIPTEN_KEEPALIVE const char *ant_start(const char *payload) { return antWeb_start(&g_antWeb_session,payload); }
EMSCRIPTEN_KEEPALIVE const char *ant_step(int n) { return antWeb_step(&g_antWeb_session,n); }
EMSCRIPTEN_KEEPALIVE void ant_free(void) { antWeb_clear(&g_antWeb_session); }
