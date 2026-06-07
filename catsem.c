/*
 * catsem.c
 *
 * Semaphore-based solution to the cats-and-mice synchronization problem
 * in OS/161.
 *
 * Rules:
 *   - Cats and mice may not eat at the same time.
 *   - Multiple cats OR multiple mice may eat simultaneously.
 *   - Each bowl can only be used by one animal at a time.
 *   - A turn mechanism prevents starvation.
 */
#include <types.h>
#include <lib.h>
#include <test.h>
#include <thread.h>
#include <synch.h>

#define NUM_CATS     6
#define NUM_MICE     6
#define NUM_BOWLS    2
#define NUM_MEALS    3

static struct semaphore *bowl_mutex[NUM_BOWLS];
static struct semaphore *cat_sem;
static struct semaphore *mouse_sem;
static struct semaphore *turn_mutex;
static struct semaphore *count_mutex;

static volatile int cats_eating  = 0;
static volatile int mice_eating  = 0;
static volatile int turn         = 0; /* 0 = cat turn, 1 = mouse turn */

static void cat_eat(int bowl) {
    kprintf("Cat eating at bowl %d\n", bowl + 1);
    clocksleep(1);
    kprintf("Cat done at bowl %d\n",  bowl + 1);
}

static void mouse_eat(int bowl) {
    kprintf("Mouse eating at bowl %d\n", bowl + 1);
    clocksleep(1);
    kprintf("Mouse done at bowl %d\n",  bowl + 1);
}

static void cat_before_eating(int bowl) {
    P(turn_mutex);
    while (turn == 1 && mice_eating > 0) {
        V(turn_mutex);
        P(cat_sem);
        P(turn_mutex);
    }
    turn = 0;
    V(turn_mutex);

    P(count_mutex);
    cats_eating++;
    V(count_mutex);

    P(bowl_mutex[bowl]);
}

static void cat_after_eating(int bowl) {
    V(bowl_mutex[bowl]);

    P(count_mutex);
    cats_eating--;
    if (cats_eating == 0) {
        P(turn_mutex);
        turn = 1;
        V(turn_mutex);
        for (int i = 0; i < NUM_MICE; i++) V(mouse_sem);
    }
    V(count_mutex);
}

static void mouse_before_eating(int bowl) {
    P(turn_mutex);
    while (turn == 0 && cats_eating > 0) {
        V(turn_mutex);
        P(mouse_sem);
        P(turn_mutex);
    }
    turn = 1;
    V(turn_mutex);

    P(count_mutex);
    mice_eating++;
    V(count_mutex);

    P(bowl_mutex[bowl]);
}

static void mouse_after_eating(int bowl) {
    V(bowl_mutex[bowl]);

    P(count_mutex);
    mice_eating--;
    if (mice_eating == 0) {
        P(turn_mutex);
        turn = 0;
        V(turn_mutex);
        for (int i = 0; i < NUM_CATS; i++) V(cat_sem);
    }
    V(count_mutex);
}

static void cat(void *p, unsigned long which) {
    (void)p;
    int bowl = (int)which % NUM_BOWLS;
    for (int i = 0; i < NUM_MEALS; i++) {
        cat_before_eating(bowl);
        cat_eat(bowl);
        cat_after_eating(bowl);
    }
}

static void mouse(void *p, unsigned long which) {
    (void)p;
    int bowl = (int)which % NUM_BOWLS;
    for (int i = 0; i < NUM_MEALS; i++) {
        mouse_before_eating(bowl);
        mouse_eat(bowl);
        mouse_after_eating(bowl);
    }
}

int catsem(int nargs, char **args) {
    (void)nargs; (void)args;

    for (int i = 0; i < NUM_BOWLS; i++)
        bowl_mutex[i] = sem_create("bowl", 1);

    cat_sem     = sem_create("cat_sem",   0);
    mouse_sem   = sem_create("mouse_sem", 0);
    turn_mutex  = sem_create("turn",      1);
    count_mutex = sem_create("count",     1);

    for (int i = 0; i < NUM_CATS; i++) thread_fork("cat",  NULL, cat,  NULL, i);
    for (int i = 0; i < NUM_MICE; i++) thread_fork("mouse",NULL, mouse,NULL, i);

    return 0;
}
