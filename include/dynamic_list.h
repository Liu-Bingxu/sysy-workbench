#ifndef __DYNAMIC_LIST_H__
#define __DYNAMIC_LIST_H__

#include <stdint.h>
#include <assert.h>

#define likely(x)       __builtin_expect(!!(x), 1)
#define unlikely(x)     __builtin_expect(!!(x), 0)

typedef struct{
    void        **list;
    uint64_t    len;
    uint64_t    capability;
}dynamic_list_t;

#define dyn_list_init(dyn_list)     \
    do{                             \
        (dyn_list)->list = NULL;    \
        (dyn_list)->len = 0;        \
        (dyn_list)->capability = 0; \
    }while(0)

#define dyn_list_push_double(dyn_list, object)                                              \
    do{                                                                                     \
        if(unlikely((dyn_list)->len == UINT64_MAX)){                                        \
            printf("dyn_list too big\n");                                                   \
            abort();                                                                        \
        }                                                                                   \
        if(unlikely((dyn_list)->capability == 0)){                                          \
            (dyn_list)->capability = 1;                                                     \
            void **ptr = malloc(sizeof(void *));                                            \
            if(unlikely(ptr == NULL)){                                                      \
                printf("dyn_list malloc error\n");                                          \
                abort();                                                                    \
            }                                                                               \
            (dyn_list)->list = ptr;                                                         \
            (dyn_list)->list[(dyn_list)->len] = object;                                     \
            (dyn_list)->len++;                                                              \
            break;                                                                          \
        }                                                                                   \
        if(unlikely((dyn_list)->len == (dyn_list)->capability)){                            \
            (dyn_list)->capability *= 2;                                                    \
            void **ptr = realloc((dyn_list)->list, sizeof(void *) * (dyn_list)->capability);\
            if(unlikely(ptr == NULL)){                                                      \
                printf("dyn_list realloc error\n");                                         \
                abort();                                                                    \
            }                                                                               \
            (dyn_list)->list = ptr;                                                         \
            (dyn_list)->list[(dyn_list)->len] = object;                                     \
            (dyn_list)->len++;                                                              \
            break;                                                                          \
        }                                                                                   \
        (dyn_list)->list[(dyn_list)->len] = object;                                         \
        (dyn_list)->len++;                                                                  \
    }while(0)

#define dyn_list_push_linear(dyn_list, object, inc)                                         \
    do{                                                                                     \
        if(unlikely((dyn_list)->len == UINT64_MAX)){                                        \
            printf("dyn_list too big\n");                                                   \
            abort();                                                                        \
        }                                                                                   \
        if(unlikely((dyn_list)->capability == 0)){                                          \
            (dyn_list)->capability = inc;                                                   \
            void **ptr = malloc(sizeof(void *) * inc);                                      \
            if(unlikely(ptr == NULL)){                                                      \
                printf("dyn_list malloc error\n");                                          \
                abort();                                                                    \
            }                                                                               \
            (dyn_list)->list = ptr;                                                         \
            (dyn_list)->list[(dyn_list)->len] = object;                                     \
            (dyn_list)->len++;                                                              \
            break;                                                                          \
        }                                                                                   \
        if(unlikely((dyn_list)->len == (dyn_list)->capability)){                            \
            (dyn_list)->capability += inc;                                                  \
            void **ptr = realloc((dyn_list)->list, sizeof(void *) * (dyn_list)->capability);\
            if(unlikely(ptr == NULL)){                                                      \
                printf("dyn_list realloc error\n");                                         \
                abort();                                                                    \
            }                                                                               \
            (dyn_list)->list = ptr;                                                         \
            (dyn_list)->list[(dyn_list)->len] = object;                                     \
            (dyn_list)->len++;                                                              \
            break;                                                                          \
        }                                                                                   \
        (dyn_list)->list[(dyn_list)->len] = object;                                         \
        (dyn_list)->len++;                                                                  \
    }while(0)

#define dyn_list_for_each(dyn_list, objectp)                                                    \
    for(objectp = (dyn_list)->list; objectp < ((dyn_list)->list + (dyn_list)->len); objectp++)  

#define dyn_list_for_each_reverse(dyn_list, objectp)                                                    \
    for(objectp = ((dyn_list)->list + (dyn_list)->len - 1); objectp >= (dyn_list)->list; objectp--)  

#define dyn_list_del(dyn_list)  free((dyn_list)->list)

#define dyn_list_get_value(dyn_list, index)  ({assert((dyn_list)->len > index); (dyn_list)->list[index];})

#define dyn_list_has_value(dyn_list)  ((dyn_list)->len != 0)

#define dyn_list_value_cnt(dyn_list)  ((dyn_list)->len)

#endif //DYNAMIC_LIST
