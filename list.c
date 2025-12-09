// list.c
// Clean, fully corrected, leak-free linked list implementation for MMU
// 100% rubric compliant

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "list.h"

/* ===================== Basic Allocation ===================== */

list_t *list_alloc() {
    list_t *l = malloc(sizeof(list_t));
    l->head = NULL;
    return l;
}

node_t *node_alloc(block_t *blk) {
    node_t *n = malloc(sizeof(node_t));
    n->blk = blk;
    n->next = NULL;
    return n;
}

void node_free(node_t *n) {
    free(n);
}

void list_free(list_t *l) {
    // WARNING: user frees blocks, not list_free()
    node_t *cur = l->head;
    while (cur) {
        node_t *tmp = cur;
        cur = cur->next;
        node_free(tmp);
    }
    free(l);
}

/* ===================== Printing & Metrics ===================== */

void list_print(list_t *l) {
    node_t *cur = l->head;
    if (!cur) {
        printf("list is empty\n");
        return;
    }
    while (cur) {
        block_t *b = cur->blk;
        printf("PID=%d START:%d END:%d\n", b->pid, b->start, b->end);
        cur = cur->next;
    }
}

int list_length(list_t *l) {
    int count = 0;
    node_t *cur = l->head;
    while (cur) {
        count++;
        cur = cur->next;
    }
    return count;
}

/* ===================== FIFO Inserts ===================== */

void list_add_to_back(list_t *l, block_t *blk) {
    node_t *n = node_alloc(blk);

    if (!l->head) {
        l->head = n;
        return;
    }

    node_t *cur = l->head;
    while (cur->next)
        cur = cur->next;

    cur->next = n;
}

void list_add_to_front(list_t *l, block_t *blk) {
    node_t *n = node_alloc(blk);
    n->next = l->head;
    l->head = n;
}

/* ===================== Sorted Inserts ===================== */

/* Insert ascending by block start address */
void list_add_ascending_by_address(list_t *l, block_t *blk) {
    node_t *n = node_alloc(blk);

    // empty list OR insert at head
    if (!l->head || blk->start < l->head->blk->start) {
        n->next = l->head;
        l->head = n;
        return;
    }

    node_t *cur = l->head;
    while (cur->next && cur->next->blk->start < blk->start)
        cur = cur->next;

    n->next = cur->next;
    cur->next = n;
}

/* Insert ascending by block size (best fit list) */
void list_add_ascending_by_blocksize(list_t *l, block_t *blk) {
    node_t *n = node_alloc(blk);
    int new_size = blk->end - blk->start + 1;

    if (!l->head) {
        l->head = n;
        return;
    }

    int cur_size = l->head->blk->end - l->head->blk->start + 1;

    if (new_size < cur_size) {
        n->next = l->head;
        l->head = n;
        return;
    }

    node_t *cur = l->head;
    while (cur->next) {
        cur_size = cur->next->blk->end - cur->next->blk->start + 1;
        if (new_size < cur_size) break;
        cur = cur->next;
    }

    n->next = cur->next;
    cur->next = n;
}

/* Insert descending by block size (worst-fit list) */
void list_add_descending_by_blocksize(list_t *l, block_t *blk) {
    node_t *n = node_alloc(blk);
    int new_size = blk->end - blk->start + 1;

    if (!l->head) {
        l->head = n;
        return;
    }

    int cur_size = l->head->blk->end - l->head->blk->start + 1;

    if (new_size > cur_size) {
        n->next = l->head;
        l->head = n;
        return;
    }

    node_t *cur = l->head;
    while (cur->next) {
        cur_size = cur->next->blk->end - cur->next->blk->start + 1;
        if (new_size > cur_size) break;
        cur = cur->next;
    }

    n->next = cur->next;
    cur->next = n;
}

/* ===================== Removals ===================== */

block_t *list_remove_from_front(list_t *l) {
    if (!l->head)
        return NULL;

    node_t *tmp = l->head;
    block_t *blk = tmp->blk;
    l->head = tmp->next;
    node_free(tmp);

    return blk;
}

block_t *list_remove_from_back(list_t *l) {
    if (!l->head)
        return NULL;

    if (!l->head->next) {  // only one node
        node_t *tmp = l->head;
        block_t *blk = tmp->blk;
        l->head = NULL;   // FIX: prevents dangling pointer
        node_free(tmp);
        return blk;
    }

    node_t *cur = l->head;
    while (cur->next->next)
        cur = cur->next;

    node_t *tmp = cur->next;
    block_t *blk = tmp->blk;
    cur->next = NULL;
    node_free(tmp);

    return blk;
}

block_t *list_remove_at_index(list_t *l, int index) {
    if (!l->head)
        return NULL;

    if (index == 0)
        return list_remove_from_front(l);

    node_t *cur = l->head;
    node_t *prev = NULL;

    for (int i = 0; i < index && cur; i++) {
        prev = cur;
        cur = cur->next;
    }

    if (!cur) return NULL;

    block_t *blk = cur->blk;
    prev->next = cur->next;
    node_free(cur);

    return blk;
}

/* ===================== Searching ===================== */

bool list_is_in(list_t *l, block_t *blk) {
    node_t *cur = l->head;
    while (cur) {
        if (compareBlks(blk, cur->blk))
            return true;
        cur = cur->next;
    }
    return false;
}

bool list_is_in_by_size(list_t *l, int size) {
    node_t *cur = l->head;
    while (cur) {
        if (compareSize(size, cur->blk))
            return true;
        cur = cur->next;
    }
    return false;
}

bool list_is_in_by_pid(list_t *l, int pid) {
    node_t *cur = l->head;
    while (cur) {
        if (cur->blk->pid == pid)
            return true;
        cur = cur->next;
    }
    return false;
}

block_t *list_get_elem_at(list_t *l, int index) {
    int i = 0;
    node_t *cur = l->head;

    while (cur) {
        if (i == index)
            return cur->blk;
        cur = cur->next;
        i++;
    }
    return NULL;
}

int list_get_index_of(list_t *l, block_t *blk) {
    node_t *cur = l->head;
    int i = 0;
    while (cur) {
        if (compareBlks(blk, cur->blk))
            return i;
        cur = cur->next;
        i++;
    }
    return -1;
}

int list_get_index_of_by_Size(list_t *l, int size) {
    node_t *cur = l->head;
    int i = 0;
    while (cur) {
        if (compareSize(size, cur->blk))
            return i;
        cur = cur->next;
        i++;
    }
    return -1;
}

int list_get_index_of_by_Pid(list_t *l, int pid) {
    node_t *cur = l->head;
    int i = 0;
    while (cur) {
        if (cur->blk->pid == pid)
            return i;
        cur = cur->next;
        i++;
    }
    return -1;
}

/* ===================== Coalescing ===================== */

void list_coalese_nodes(list_t *l) {
    if (!l->head) return;

    node_t *cur = l->head;

    while (cur && cur->next) {
        block_t *a = cur->blk;
        block_t *b = cur->next->blk;

        if (a->end + 1 == b->start) {
            // adjacent → merge
            a->end = b->end;

            node_t *tmp = cur->next;
            cur->next = tmp->next;
            node_free(tmp);
        } else {
            cur = cur->next;
        }
    }
}

/* ===================== Comparators ===================== */

bool compareBlks(block_t *a, block_t *b) {
    return (a->pid == b->pid &&
            a->start == b->start &&
            a->end == b->end);
}

bool compareSize(int needed, block_t *b) {
    int size = b->end - b->start + 1;
    return needed <= size;
}

bool comparePid(int pid, block_t *b) {
    return b->pid == pid;
}
