# Descriptif du fonctionnement de mthread

## Types de données

### `mthread_tst_t`
Un entier volatil dont la valeur ne sera jamais autre chose que 0 ou 1 (booléen). Utilisé comme spinlock. Déclaré et défini dans `mthread.h`.

### `struct mthread_list_s`
Un pointeur vers la première cellule d'une liste de threads utilisateur (`struct mthread_s`), un pointeur vers la dernière de cette liste et un spinlock (`mthread_tst_t`) pour rendre les accès atomiques. Déclaré dans `mthread.h`, défini dans `mthread_internal.h`.

### `mthread_list_t`
Alias pour `struct mthread_list_s`. Déclaré dans `mthread.h`.

### `struct mthread_s`
Une cellule contenant les données d'un thread utilisateur, et un pointeur vers une autre cellule (utile pour les listes). Déclaré dans `mthread.h`, défini dans `mthread_internal.h`.
```c
struct mthread_s{
  ucontext_t uc; // contexte
  volatile void * res; // contiendra la valeur de retour de la fonction appelée
  void* arg; // argument de la fonction appelée
  void *(*__start_routine) (void *); // fonction appelée comme point de départ du thread (comme main pour le thread master)
  volatile struct mthread_s* next; // si le thread est dans une liste, élément suivant de la liste. Contrainte : un thread est dans une seule liste à la fois.
  volatile mthread_status_t status; // RUNNING, BLOCKED, ZOMBIE
  int not_migrable; // booléen
  mthread_virtual_processor_t *vp; // vp associé au thread
  void* stack; // pile allouée dans le tas
};
```

### `mthread_t`
Pointeur vers un `struct mthread_s`, défini dans `mthread.h`.

### `struct mthread_attr_s`
Type déclaré dans `mthread.h` non implémenté, un pointeur vers ce type de données est utilisé par `mthread_create` (qui pour l'instant ne sait traiter que le cas où le pointeur est NULL).

### `mthread_attr_t`
Alias pour `struct mthread_attr_s`. Déclaré dans `mthread.h`.

### `struct mthread_mutex_s`
Contient un nombre de threads, un spinlock et une liste de threads. Déclaré et défini dans `mthread.h`

### `mthread_mutex_t`
Alias pour `struct mthread_mutex_s`. Déclaré dans `mthread.h`.

### `struct mthread_mutexattr_s`
Type déclaré dans `mthread.h`, non implémenté, un pointeur vers ce type de données est utilisé par `mthread_mutex_init`.

### `mthread_mutexattr_t`
Alias pour `struct mthread_mutexattr_s`. Déclaré dans `mthread.h`.

### `struct mthread_cond_s`
Type déclaré dans `mthread.h`, à implémenter.

### `mthread_cond_t`
Alias pour `struct mthread_cond_s`. Déclaré dans `mthread.h`.

### `struct mthread_condattr_s`
Type déclaré dans `mthread.h`, non implémenté.

### `mthread_condattr_t`
Alias pour `struct mthread_condattr_s`. Déclaré dans `mthread.h`.

### `mthread_key_t`
Juste un `unsigned int`, déclaré et défini dans `mthread.h`.

### `struct mthread_once_s`
Type déclaré dans `mthread.h`, non implémenté.

### `mthread_once_t`
Alias pour `struct mthread_once_s`. Déclaré dans `mthread.h`.

### `struct mthread_sem_s`
Type déclaré dans `mthread.h`, à implémenter.

### `mthread_sem_t`
Alias pour `struct mthread_sem_s`. Déclaré dans `mthread.h`.

### `mthread_virtual_processor_t`
Déclaré et défini dans `mthread_internal.h`.
```c
typedef struct {
  struct mthread_s* idle;
  volatile struct mthread_s* current;
  mthread_list_t ready_list;
  int rank;
  volatile int state;
  volatile struct mthread_s* resched;
  volatile mthread_tst_t *p;
}mthread_virtual_processor_t;
```
Si `p != NULL`, c'est un pointeur vers un spinlock que `mthread_yield()` a pour rôle de déverrouiller, car le thread qui l'a verrouillé est obligé de yield avant de le déverrouiller (exemple : mutex).

### `mthread_status_t`
3 états possibles : `RUNNING, BLOCKED, ZOMBIE`. Déclaré et défini dans `mthread_internal.h`.

## Fonctions

### `int mthread_create (mthread_t * __threadp, const mthread_attr_t * __attr, void *(*__start_routine) (void *), void *__arg)`
Déclarée dans `mthread.h`.

### `mthread_t mthread_self ()`
Déclarée dans `mthread.h`.

### `int mthread_equal (mthread_t __thread1, mthread_t __thread2)`
Vérifie si deux threads sont identiques, i.e. ont le même emplacement mémoire (ne regarde pas le contenu). Déclarée dans `mthread.h`, implémentée dans `mthread.c`

### `void mthread_exit (void *__retval)`
Déclarée dans `mthread.h`.

### `int mthread_join (mthread_t __th, void **__thread_return)`
Déclarée dans `mthread.h`.

### `int mthread_mutex_init (mthread_mutex_t * __mutex, const mthread_mutexattr_t * __mutex_attr)`
Déclarée dans `mthread.h`.

### `int mthread_mutex_destroy (mthread_mutex_t * __mutex)`
Déclarée dans `mthread.h`.

### `int mthread_mutex_trylock (mthread_mutex_t * __mutex)`
Déclarée dans `mthread.h`.

### `int mthread_mutex_lock (mthread_mutex_t * __mutex)`
Déclarée dans `mthread.h`.

### `int mthread_mutex_unlock (mthread_mutex_t * __mutex)`
Déclarée dans `mthread.h`.

### `int mthread_cond_init (mthread_cond_t * __cond, const mthread_condattr_t * __cond_attr)`
Déclarée dans `mthread.h`.

### `int mthread_cond_destroy (mthread_cond_t * __cond)`
Déclarée dans `mthread.h`.

### `int mthread_cond_signal (mthread_cond_t * __cond)`
Déclarée dans `mthread.h`.

### `int mthread_cond_broadcast (mthread_cond_t * __cond)`
Déclarée dans `mthread.h`.

### `int mthread_cond_wait (mthread_cond_t * __cond, mthread_mutex_t * __mutex)`
Déclarée dans `mthread.h`.

### `int mthread_key_create (mthread_key_t * __key, void (*__destr_function) (void *))`
Déclarée dans `mthread.h`.

### `int mthread_key_delete (mthread_key_t __key)`
Déclarée dans `mthread.h`.

### `int mthread_setspecific (mthread_key_t __key, const void *__pointer)`
Déclarée dans `mthread.h`.

### `void *mthread_getspecific (mthread_key_t __key)`
Déclarée dans `mthread.h`.

### `int mthread_once (mthread_once_t * __once_control, void (*__init_routine) (void))`
Déclarée dans `mthread.h`.

### `int mthread_sem_init (mthread_sem_t * sem, unsigned int value)`
Déclarée dans `mthread.h`.

### `int mthread_sem_wait (mthread_sem_t * sem)`
Déclarée dans `mthread.h`.

### `int mthread_sem_post (mthread_sem_t * sem)`
Déclarée dans `mthread.h`.

### `int mthread_sem_getvalue (mthread_sem_t * sem, int *sval)`
Déclarée dans `mthread.h`.

### `int mthread_sem_trywait (mthread_sem_t * sem)`
Déclarée dans `mthread.h`.

### `int mthread_sem_destroy (mthread_sem_t * sem)`
Déclarée dans `mthread.h`.

### `void mthread_yield()`
Crée un log et `__mthread_yield` le processeur virtuel du thread appelant. Déclarée dans `mthread.h`, implémentée dans `mthread.c`.


### `mthread_test_and_set (mthread_tst_t *atomic)`
Crée une variable égale à 1, échange atomiquement `*atomic` avec cette variable et retourne cette variable. Déclarée dans `mthread_internal.h`, implémentée dans `mthread_tst.c`.

### `mthread_spinlock_lock (mthread_tst_t *atomic)`
Verrou par boucle infinie d'attente active. Fait des `mthread_test_and_set` et des `sched_yield` jusqu'à ce que `mthread_test_and_set` retourne 0, c'est-à-dire si on a remplacé 0 par 1 dans `*atomic`. Déclarée dans `mthread_internal.h`, implémentée dans `mthread_tst.c`.

### `mthread_spinlock_unlock (mthread_tst_t *atomic)`
Écrit 0 dans `*atomic`. Les sections de code entourées par `mthread_spinlock_lock(atomic)` et `mthread_spinlock_unlock(atomic)` ne peuvent pas être exécutées en même temps (mutex du pauvre). Déclarée dans `mthread_internal.h`, implémentée dans `mthread_tst.c`.

### `int mthread_get_vp_rank()`
Récupère l'indice dans le tableau global du processeur virtuel du thread kernel appelant. Déclarée dans `mthread_internal.h`, implémentée dans `mthread.c`.

  
### `void __not_implemented (const char *func, char *file, int line)`
Signale à l'utilisateur qu'il s'est servi d'une fonction `func` non implémentée, à implémenter dans `file` à la ligne `line` et abort le processus. Déclarée dans `mthread_internal.h`, implémentée dans `mthread_debug.c`.

### `void *safe_malloc (size_t size)`
Pareil que `malloc`, mais abort le processus en cas d'erreur au lieu de retourner `NULL`. Déclarée dans `mthread_internal.h`, implémentée dans `mthread_debug.c`.

### `int mthread_log (char* part, const char *format, ...)`
Déclarée dans `mthread_internal.h`, implémentée dans `mthread_debug.c`.

### `int mthread_log_init ()`
Déclarée dans `mthread_internal.h`, implémentée dans `mthread_debug.c`.

### `void mthread_insert_first (struct mthread_s* item, mthread_list_t* list)`
Insère un thread en tête de liste. Notons que cela change la valeur de sa composante `next`, donc le thread ne doit pas être déjà présent dans une liste au moment où cette fonction est appelée. Déclarée dans `mthread_internal.h`, implémentée dans `mthread.c`.

### `void mthread_insert_last (struct mthread_s* item, mthread_list_t* list)`
Insère un thread en queue de liste. Notons que cela change la valeur de sa composante `next`, donc le thread ne doit pas être déjà présent dans une liste au moment où cette fonction est appelée. Déclarée dans `mthread_internal.h`, implémentée dans `mthread.c`.

### `struct mthread_s* mthread_remove_first (mthread_list_t* list)`
Supprime un thread en tête de liste et le retourne, ou retourne `NULL` si la liste est vide. Ne modifie pas la composante `next` du thread enlevé. Déclarée dans `mthread_internal.h`, implémentée dans `mthread.c`.

### `void __mthread_yield (mthread_virtual_processor_t* vp)`
Déclare supprime son thread en tête de `ready_list` et le place dans `next`. Si sa liste est vide, en vole un autre avec `mthread_work_take`. Si son `resched` n'est pas `NULL`, insère `resched` en queue de `ready_list` et le met à `NULL`. Si le thread courant n'est pas `idle` et est dans l'état `RUNNING`, il est placé dans resched. Si le thread courant n'est pas `idle` et que `next` est toujours `NULL`, `next` devient `idle`. Si `next` n'est pas `NULL`, place `next` en `current` et swapcontext. Le thread `next` reprend son exécution, et s'il reprend au même emplacement dans `__sched_yield`, libère un éventuel spinlock verrouillé par le processus précédent. Déclarée dans `mthread_internal.h`, implémentée dans `mthread.c`.

### `mthread_virtual_processor_t* mthread_get_vp ()`
Retourne l'adresse du processeur virtuel associé au thread noyau appelant. Déclarée dans `mthread_internal.h`, implémentée dans `mthread.c`.




### `mthread_list_init(mthread_list_t* list)`
Initialise une liste de threads vide non verrouillée qui doit être allouée au préalable. Déclarée nulle part, implémentée dans `mthread.c`

### `struct mthread_s* mthread_work_take (mthread_virtual_processor_t* vp)`
Retire le thread en tête de `ready_list` du premier processeur virtuel qui n'est pas `vp` et le retourne, puis crée un log `LOAD BALANCE : Work <thread pointer> from <other virtual processor id> to <vp id>`. Si aucun thread n'est trouvé, `sched_yield()` et retourne `NULL`. Déclarée nulle part, implémentée dans `mthread.c`


## Macros

### `TWO_LEVEL`
Définie dans `mthread.c`, elle permet l'usage de pthreads pour créer des coeurs virtuels sur des threads kernel.

### `MTHREAD_LWP`
Définie dans `mthread.c`, nombre de processeurs virtuels à créer.

### `MTHREAD_LIST_INIT`
Liste de threads vide avec spinlock déverrouillé, définie comme `{NULL, NULL, 0}` dans `mthread_internal.h`.

### `MTHREAD_DEFAULT_STACK`
Taille par défaut (en octets) des piles des threads. Définie dans `mthread.c` à 128 Ko.

### `MTHREAD_MAX_VIRTUAL_PROCESSORS`
Nombre de processeurs virtuels alloués en mémoire (ils ne sont pas tous utilisés). Défini à 256 dans `mthread.c`

### `*_ARCH` et `USE_ASM_GENERIC`
Une et une seule de ces macros est définie à la compilation et décidée selon l'architecture sur laquelle on compile. Permet d'utiliser le langage assembleur adéquat lorsqu'il est nécessaire. Valeurs possibles : `i686_ARCH`, `x86_64_ARCH`, `sparc_ARCH`, `ia64_ARCH` pour les architectures reconnues, `USE_ASM_GENERIC` est définie dans `mthread_tst.c` si aucune d'entre elles n'est reconnue.

## Variables globales

### `virtual_processors`

