#include "mock.h"

typedef struct {
    double at_s;
    const char *line;
} MockLine;

static const MockLine SCRIPT[] = {
    {  0.0, "WELCOME|1|Ana|482913" },
    {  0.0, "LOBBY|1|Ana" },
    {  1.5, "LOBBY|3|Ana,Ben,Cy" },
    {  3.0, "QUESTION|0|2|10000|Which layer of the OSI model does TCP operate at?|Network|Transport|Session|Data Link" },
    {  4.5, "LOCKED|0|2" },
    {  6.0, "REVEAL|0|2" },
    {  6.0, "RESULT|0|2|1|950|950|1" },
    {  6.0, "RANK|1|3|-|0|Ben|950" },
    {  6.0, "LEADERBOARD|3|Ana:950,Ben:0,Cy:0" },
    { 11.0, "QUESTION|1|2|10000|Which protocol resolves a host name to an IP address?|DNS|ARP|DHCP|ICMP" },
    { 12.5, "LOCKED|1|1" },
    { 14.0, "REVEAL|1|1" },
    { 14.0, "RESULT|1|1|1|1050|2000|2" },
    { 14.0, "RANK|1|3|-|0|Ben|1050" },
    { 14.0, "LEADERBOARD|3|Ana:2000,Ben:950,Cy:0" },
    { 19.0, "GAMEOVER|3|Ana:2000,Ben:950,Cy:0" },
    { 19.0, "RANK|1|3|-|0|Ben|1050" },
};

#define SCRIPT_LEN (sizeof SCRIPT / sizeof SCRIPT[0])

void mock_init(Mock *m) {
    m->next = 0;
    m->start = 0;
    m->started = false;
}

void mock_poll(Mock *m, EventQueue *q, double now) {
    if (!m->started) {
        m->start = now;
        m->started = true;
    }
    while (m->next < SCRIPT_LEN && now - m->start >= SCRIPT[m->next].at_s) {
        if (evq_push_line(q, SCRIPT[m->next].line) != EVQ_OK) {
            return;
        }
        m->next++;
    }
}

bool mock_done(const Mock *m) {
    return m->next >= SCRIPT_LEN;
}
