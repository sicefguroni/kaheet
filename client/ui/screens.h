#ifndef KAHEET_UI_SCREENS_H
#define KAHEET_UI_SCREENS_H

#include "state.h"

UiAction screen_title(const ClientState *s);
UiAction screen_lobby(const ClientState *s);
UiAction screen_host_lobby(const ClientState *s);
UiAction screen_question(const ClientState *s);
UiAction screen_host_question(const ClientState *s);
UiAction screen_result(const ClientState *s);
UiAction screen_leaderboard(const ClientState *s);
UiAction screen_podium(const ClientState *s);
UiAction screen_error(const ClientState *s);

#endif
