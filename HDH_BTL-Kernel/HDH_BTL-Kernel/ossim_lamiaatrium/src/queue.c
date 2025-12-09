#include <stdio.h>
#include <stdlib.h>
#include "queue.h"
void enqueue(struct queue_t *q, struct pcb_t *proc) {
    if (q->size >= MAX_QUEUE_SIZE) {
        return;
    }
    q->proc[q->size++] = proc;
}

struct pcb_t *dequeue(struct queue_t *q) {
    if (q->size == 0)
        return NULL;
    struct pcb_t *p = q->proc[0];
    for (int i = 0; i < q->size - 1; i++) {
        q->proc[i] = q->proc[i + 1];
    }
    q->size--;
    return p;
}

struct pcb_t *purgequeue(struct queue_t *q, struct pcb_t *proc) {
    for (int i = 0; i < q->size; i++) {
        if (q->proc[i] == proc) {
            for (int j = i; j < q->size - 1; j++) {
                q->proc[j] = q->proc[j + 1];
            }
            q->size--;
            return proc;
        }
    }
    return NULL;
}
int empty(struct queue_t *q) {
    return q->size == 0;
}