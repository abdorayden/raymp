/****************************************************************************************/
/*  Copyright (c) 2025-2026 Ray Den 								*/
/*  											*/ 
/*  Permission is hereby granted, free of charge, to any person obtaining a copy 	*/
/*  of this software and associated documentation files (the "Software"), to deal 	*/
/*  in the Software without restriction, including without limitation the rights 	*/
/*  to use, copy, modify, merge, publish, distribute, sublicense, and/or sell 		*/
/*  copies of the Software, and to permit persons to whom the Software is 		*/
/*  furnished to do so, subject to the following conditions: 				*/
/*  											*/ 
/*  The above copyright notice and this permission notice shall be included in 		*/
/*  all copies or substantial portions of the Software. 				*/
/*  											*/ 
/*  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR 		*/
/*  IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, 		*/
/*  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE 	*/
/*  AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER 		*/
/*  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, 	*/
/*  OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN 		*/
/*  THE SOFTWARE. 									*/
/*  											*/ 
/****************************************************************************************/

#ifndef QUEUE_RMP_C
#define QUEUE_RMP_C

#define STACK

#include "../../lua/include/lua.h"
#include "../../lua/include/lauxlib.h"
#include "simply.h"
#include "stack.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#include <lua.h>
#include <lauxlib.h>
#include <stdlib.h>
#include <stddef.h>

struct qnode { struct qnode *next, *prev; };
struct qhead { struct qnode *next, *prev; };

static inline void qhead_init(struct qhead *h) {
    h->next = h->prev = (struct qnode *)h;
}
static inline int q_empty(const struct qhead *h) {
    return h->next == (const struct qnode *)h;
}
static inline void q_push_back(struct qhead *h, struct qnode *n) {
    n->prev = h->prev; n->next = (struct qnode *)h;
    h->prev->next = n; h->prev = n;
}
static inline void q_push_front(struct qhead *h, struct qnode *n) {
    n->next = h->next; n->prev = (struct qnode *)h;
    h->next->prev = n; h->next = n;
}
static inline void q_remove(struct qnode *n) {
    n->prev->next = n->next; n->next->prev = n->prev;
    n->next = n->prev = NULL;
}
static inline struct qnode *q_pop_front(struct qhead *h) {
    if (q_empty(h)) return NULL;
    struct qnode *n = h->next;
    q_remove(n);
    return n;
}
#define container_of(ptr, type, member) \
    ((type *)((char *)(ptr) - offsetof(type, member)))

typedef struct lnode {
    struct qnode link;
    int ref;               /* luaL_ref into registry */
} lnode;

typedef struct lqueue {
    struct qhead head;
    size_t count;
    size_t cap;            /* 0 = unbounded */
} lqueue;

static struct qhead free_nodes;
static int free_nodes_ready = 0;

static lnode *node_alloc(void) {
    if (!free_nodes_ready) { qhead_init(&free_nodes); free_nodes_ready = 1; }
    struct qnode *qn = q_pop_front(&free_nodes);
    if (qn) return container_of(qn, lnode, link);
    return malloc(sizeof(lnode));
}
static void node_free(lnode *n) {
    q_push_front(&free_nodes, &n->link);   /* recycle */
}

/* q:push(v) -> q  (or raises if bounded & full) */
static int lq_push(STATE) {
    lqueue *q = luaL_checkudata(L, 1, "lqueue");
    if (q->cap && q->count >= q->cap)
        return luaL_error(L, "queue full (cap=%d)", (int)q->cap);
    lnode *n = node_alloc();
    if (!n) return luaL_error(L, "out of memory");
    lua_pushvalue(L, 2);                        /* dup value */
    n->ref = luaL_ref(L, LUA_REGISTRYINDEX);    /* anchor it */
    q_push_back(&q->head, &n->link);
    q->count++;
    lua_settop(L, 1);
    return 1;                                    /* return self */
}

/* q:pop() -> value | nil */
static int lq_pop(STATE) {
    lqueue *q = luaL_checkudata(L, 1, "lqueue");
    struct qnode *qn = q_pop_front(&q->head);
    if (!qn) { lua_pushnil(L); return 1; }
    lnode *n = container_of(qn, lnode, link);
    lua_rawgeti(L, LUA_REGISTRYINDEX, n->ref);
    luaL_unref(L, LUA_REGISTRYINDEX, n->ref);
    node_free(n);
    q->count--;
    return 1;
}

/* q:peek() -> value | nil */
static int lq_peek(STATE) {
    lqueue *q = luaL_checkudata(L, 1, "lqueue");
    if (q_empty(&q->head)) { lua_pushnil(L); return 1; }
    lnode *n = container_of(q->head.next, lnode, link);
    lua_rawgeti(L, LUA_REGISTRYINDEX, n->ref);
    return 1;
}

/* q:len() -> n */
static int lq_len(STATE) {
    lqueue *q = luaL_checkudata(L, 1, "lqueue");
    lua_pushinteger(L, (lua_Integer)q->count);
    return 1;
}

/* q:isEmpty() -> bool */
static int lq_isempty(STATE) {
    lqueue *q = luaL_checkudata(L, 1, "lqueue");
    lua_pushboolean(L, q_empty(&q->head));
    return 1;
}

/* q:clear() */
static int lq_clear(STATE) {
    lqueue *q = luaL_checkudata(L, 1, "lqueue");
    struct qnode *qn;
    while ((qn = q_pop_front(&q->head))) {
        lnode *n = container_of(qn, lnode, link);
        luaL_unref(L, LUA_REGISTRYINDEX, n->ref);
        node_free(n);
    }
    q->count = 0;
    return 0;
}

/* __gc: drain to avoid leaking registry refs */
static int lq_gc(STATE) {
    lqueue *q = luaL_checkudata(L, 1, "lqueue");
    struct qnode *qn;
    while ((qn = q_pop_front(&q->head))) {
        lnode *n = container_of(qn, lnode, link);
        luaL_unref(L, LUA_REGISTRYINDEX, n->ref);
        node_free(n);
    }
    q->count = 0;
    return 0;
}

/* lqueue.new([cap]) */
static int lq_new(STATE) {
    size_t cap = 0;
    if (!lua_isnoneornil(L, 1)) cap = (size_t)luaL_checkinteger(L, 1);
    lqueue *q = lua_newuserdatauv(L, sizeof *q, 0);
    qhead_init(&q->head);
    q->count = 0;
    q->cap = cap;
    luaL_setmetatable(L, "lqueue");
    return 1;
}

static const luaL_Reg lq_methods[] = {
    {"push",   lq_push},
    {"pop",    lq_pop},
    {"peek",   lq_peek},
    {"len",    lq_len},
    {"isEmpty",lq_isempty},
    {"clear",  lq_clear},
    {"__gc",   lq_gc},
    {NULL, NULL}
};

int luaopen_rmp_lqueue(STATE) {
    if (!free_nodes_ready) { qhead_init(&free_nodes); free_nodes_ready = 1; }

    luaL_newmetatable(L, "lqueue");
    luaL_setfuncs(L, lq_methods, 0);
    lua_pushvalue(L, -1);
    lua_setfield(L, -2, "__index");

    static const luaL_Reg lq_lib[] = {
        {"new", lq_new},
        {NULL, NULL}
    };
    luaL_newlib(L, lq_lib);   /* ← single argument, compiles */
    return 1;
}

#endif /* QUEUE_RMP_C */
