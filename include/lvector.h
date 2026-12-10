#ifndef L_VECTOR_H_
#define L_VECTOR_H_

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>

#define __lvector_max(a, b) (((a) >= (b)) ? (a) : (b))

#define lvector(type)                                                          \
  struct {                                                                     \
    type *arr;                                                                 \
    union {                                                                    \
      size_t len;                                                              \
      size_t size;                                                             \
    };                                                                         \
    size_t rsize;                                                              \
    void (*destr)(type *);                                                     \
  }

#define lvector_destroy(vector)                                                \
  {                                                                            \
    lvector_clear(vector);                                                     \
    free((vector).arr);                                                        \
    memset(&vector, 0, sizeof(vector));                                        \
  }

#define lvector_type_size(vector) sizeof(*((vector).arr))

#define lvector_create(vector, reserved_size, destructor)                      \
  ({                                                                           \
    int __lvector_create_ret = 0;                                              \
                                                                               \
    memset(&vector, 0, sizeof(vector));                                        \
    (vector).rsize = (reserved_size);                                          \
    if ((vector).rsize != 0)                                                   \
      (vector).arr = malloc(lvector_type_size(vector) * (vector).rsize);       \
    if ((vector).rsize != 0 && (vector).arr == NULL) {                         \
      memset(&(vector), 0, sizeof(vector));                                    \
      __lvector_create_ret = -1;                                               \
    } else {                                                                   \
      (vector).len = 0;                                                        \
      (vector).destr = destructor;                                             \
    }                                                                          \
    __lvector_create_ret;                                                      \
  })

#define lvector_size(vector) ((vector).len)

#define lvector_resize(vector, newsize)                                        \
  ({                                                                           \
    int __lvector_resize_ret = 0;                                              \
    size_t __lvector_resize_newsize = (newsize);                               \
                                                                               \
    if (__lvector_resize_newsize == 0) {                                       \
      lvector_clear(vector);                                                   \
    } else if (__lvector_resize_newsize != (vector).rsize) {                   \
      for (size_t __lvector_resize_iterator = __lvector_resize_newsize;        \
           __lvector_resize_iterator < (vector).len;                           \
           ++__lvector_resize_iterator) {                                      \
        if ((vector).destr != NULL) {                                          \
          (vector).destr(&(vector).arr[__lvector_resize_iterator]);            \
        }                                                                      \
      }                                                                        \
      if (__lvector_resize_newsize < (vector).len) {                           \
        (vector).len = __lvector_resize_newsize;                               \
      }                                                                        \
      void *__lvector_resize_p = realloc(                                      \
          (vector).arr, __lvector_resize_newsize * lvector_type_size(vector)); \
      if (__lvector_resize_p != NULL) {                                        \
        (vector).rsize = __lvector_resize_newsize;                             \
        (vector).arr = __lvector_resize_p;                                     \
      } else {                                                                 \
        __lvector_resize_ret = -1;                                             \
      }                                                                        \
    }                                                                          \
    __lvector_resize_ret;                                                      \
  })

#define lvector_capacity(vector) ((vector).rsize)

#define lvector_empty(vector) ((vector).len == 0)

#define lvector_reserve(vector, reserve_size)                                  \
  ({                                                                           \
    int __lvector_reserve_ret = 0;                                             \
                                                                               \
    size_t __lvector_reserve_size = (reserve_size);                            \
    if (lvector_capacity(vector) < __lvector_reserve_size) {                   \
      __lvector_reserve_ret = lvector_resize(vector, __lvector_reserve_size);  \
    }                                                                          \
    __lvector_reserve_ret;                                                     \
  })

#define lvector_shrink_to_fit(vector)                                          \
  lvector_resize(vector, lvector_size(vector))

#define lvector_front(vector) (&(vector).arr[0])

#define lvector_back(vector) (&(vector).arr[(vector).len - 1])

#define lvector_data(vector) ((vector).arr)

/* copier may be NULL (shallow copy). On copier failure, vector_dest is
 * destroyed and -1 returned. */
#define lvector_assign(vector_dest, vector_src, copier)                        \
  ({                                                                           \
    int __lvector_assign_ret = lvector_create(                                 \
        vector_dest, lvector_size(vector_src), (vector_src).destr);            \
    __auto_type __lvector_assign_copier = __builtin_choose_expr(               \
        __builtin_types_compatible_p(__typeof__(copier), void *),              \
        (int (*)(__typeof__((vector_dest).arr),                                \
                 __typeof__((vector_src).arr)))0,                              \
        copier);                                                               \
                                                                               \
    lvector_for(__lvector_assign_iterator, vector_src) {                       \
      if (__lvector_assign_ret != 0)                                           \
        break;                                                                 \
      if (__lvector_assign_copier == NULL) {                                   \
        (vector_dest).arr[__lvector_assign_iterator] =                         \
            (vector_src).arr[__lvector_assign_iterator];                       \
      } else if (__lvector_assign_copier(                                      \
                     &(vector_dest).arr[__lvector_assign_iterator],            \
                     &(vector_src).arr[__lvector_assign_iterator]) != 0) {     \
        __lvector_assign_ret = -1;                                             \
        lvector_destroy(vector_dest);                                          \
        break;                                                                 \
      }                                                                        \
      (vector_dest).len = __lvector_assign_iterator + 1;                       \
    }                                                                          \
    __lvector_assign_ret;                                                      \
  })

#define lvector_copy(vector_dest, vector_src, copier)                          \
  lvector_assign(vector_dest, vector_src, copier)

#define lvector_push_back(vector, new_item)                                    \
  ({                                                                           \
    int __lvector_push_back_ret = 0;                                           \
                                                                               \
    if ((vector).len == (vector).rsize) {                                      \
      __lvector_push_back_ret =                                                \
          lvector_resize(vector, __lvector_max(1, (vector).rsize * 2));                  \
    }                                                                          \
    if (__lvector_push_back_ret == 0 && (vector).len < (vector).rsize) {       \
      (vector).arr[(vector).len] = new_item;                                   \
      ++(vector).len;                                                          \
    }                                                                          \
    __lvector_push_back_ret;                                                   \
  })

#define lvector_push_front(vector, new_item) lvector_insert(vector, 0, new_item)

#define lvector_pop_back(vector)                                               \
  {                                                                            \
    if (lvector_size(vector) != 0)                                             \
      lvector_erase(vector, (lvector_size(vector) - 1));                       \
  }

#define lvector_pop_front(vector)                                              \
  {                                                                            \
    if (lvector_size(vector) != 0)                                             \
      lvector_erase(vector, 0);                                                \
  }

#define lvector_insert(vector, position, new_item)                             \
  ({                                                                           \
    int __lvector_insert_ret = -1;                                             \
    size_t __lvector_insert_pos = (position);                                  \
                                                                               \
    if (__lvector_insert_pos <= lvector_size(vector)) {                        \
      __lvector_insert_ret = 0;                                                \
      if ((vector).len == (vector).rsize) {                                    \
        __lvector_insert_ret =                                                 \
            lvector_resize(vector, __lvector_max(1, (vector).rsize * 2));      \
      }                                                                        \
      if (__lvector_insert_ret == 0) {                                         \
        memmove(&(vector).arr[__lvector_insert_pos + 1],                       \
                &(vector).arr[__lvector_insert_pos],                           \
                (lvector_size(vector) - __lvector_insert_pos) *                \
                    lvector_type_size(vector));                                \
        (vector).arr[__lvector_insert_pos] = new_item;                         \
        ++(vector).len;                                                        \
      }                                                                        \
    }                                                                          \
    __lvector_insert_ret;                                                      \
  })

#define __lvector_erase_impl(vector, position, destroy)                        \
  ({                                                                           \
    int __lvector_erase_ret = -1;                                              \
    size_t __lvector_erase_pos = (position);                                   \
                                                                               \
    if (__lvector_erase_pos < lvector_size(vector)) {                          \
      if ((destroy) && (vector).destr != NULL)                                 \
        (vector).destr(&(vector).arr[__lvector_erase_pos]);                    \
      memmove(&(vector).arr[__lvector_erase_pos],                              \
              &(vector).arr[__lvector_erase_pos + 1],                          \
              (lvector_size(vector) - __lvector_erase_pos - 1) *               \
                  lvector_type_size(vector));                                  \
      --(vector).len;                                                          \
      __lvector_erase_ret = 0;                                                 \
    }                                                                          \
    __lvector_erase_ret;                                                       \
  })

#define lvector_erase(vector, position)                                        \
  __lvector_erase_impl(vector, position, 1)

#define lvector_erase_no_destructor(vector, position)                          \
  __lvector_erase_impl(vector, position, 0)

#define lvector_erase_item(vector, item)                                       \
  {                                                                            \
    for (size_t __lvector_erase_item_iterator = 0;                             \
         __lvector_erase_item_iterator < lvector_size(vector);                 \
         ++__lvector_erase_item_iterator)                                      \
      if ((vector).arr[__lvector_erase_item_iterator] == item) {               \
        lvector_erase(vector, __lvector_erase_item_iterator);                  \
        break;                                                                 \
      }                                                                        \
  }

#define lvector_erase_item_no_destructor(vector, item)                                       \
  {                                                                                          \
    for (size_t __lvector_erase_item_no_destructor_iterator = 0;                             \
         __lvector_erase_item_no_destructor_iterator < lvector_size(vector);                 \
         ++__lvector_erase_item_no_destructor_iterator)                                      \
      if ((vector).arr[__lvector_erase_item_no_destructor_iterator] == item) {               \
        lvector_erase_no_destructor(vector, __lvector_erase_item_no_destructor_iterator);    \
        break;                                                                               \
      }                                                                                      \
  }

#define lvector_erase_from_ptr(vector, ptr)                                    \
  lvector_erase(vector, ((uintptr_t)ptr - (uintptr_t)lvector_front(vector)) /  \
                            lvector_type_size(vector))

#define lvector_erase_from_ptr_no_destructor(vector, ptr)                                    \
  lvector_erase_no_destructor(vector, ((uintptr_t)ptr - (uintptr_t)lvector_front(vector)) /  \
                            lvector_type_size(vector))

/* Single pass: O(n) whatever the number of erased items. */
#define __lvector_remove_if(vector, item_name, condition, destroy)             \
  ({                                                                           \
    size_t __lvector_remove_if_kept = 0;                                       \
    size_t __lvector_remove_if_count = lvector_size(vector);                   \
                                                                               \
    for (size_t __lvector_remove_if_iterator = 0;                              \
         __lvector_remove_if_iterator < __lvector_remove_if_count;             \
         ++__lvector_remove_if_iterator) {                                     \
      __typeof__((vector).arr) item_name =                                     \
          &(vector).arr[__lvector_remove_if_iterator];                         \
      if (condition) {                                                         \
        if ((destroy) && (vector).destr != NULL)                               \
          (vector).destr(item_name);                                           \
      } else {                                                                 \
        (vector).arr[__lvector_remove_if_kept++] = *item_name;                 \
      }                                                                        \
    }                                                                          \
    (vector).len = __lvector_remove_if_kept;                                   \
    (__lvector_remove_if_count - __lvector_remove_if_kept);                    \
  })

#define lvector_erase_if(vector, condition_function, ...)                      \
  __lvector_remove_if(vector, __lvector_erase_if_item,                         \
                      condition_function(__lvector_erase_if_item,              \
                                         ##__VA_ARGS__) == 0,                  \
                      1)

#define lvector_erase_if_no_destructor(vector, condition_function, ...)        \
  __lvector_remove_if(vector, __lvector_erase_if_item,                         \
                      condition_function(__lvector_erase_if_item,              \
                                         ##__VA_ARGS__) == 0,                  \
                      0)

#define lvector_macro_erase_if(vector, item_name, condition)                   \
  __lvector_remove_if(vector, __lvector_macro_erase_if_item, ({                \
                        const __typeof__(*(vector).arr) *item_name =           \
                            __lvector_macro_erase_if_item;                     \
                        (condition);                                           \
                      }),                                                      \
                      1)

#define lvector_macro_erase_if_no_destructor(vector, item_name, condition)     \
  __lvector_remove_if(vector, __lvector_macro_erase_if_item, ({                \
                        const __typeof__(*(vector).arr) *item_name =           \
                            __lvector_macro_erase_if_item;                     \
                        (condition);                                           \
                      }),                                                      \
                      0)

#define lvector_find_if(vector, condition_function, ...)                       \
  ({                                                                           \
    __typeof__(*(vector.arr)) *__lvector_find_if_item_found = NULL;            \
                                                                               \
    for (size_t __lvector_find_if_iterator = 0;                                \
         __lvector_find_if_iterator < lvector_size(vector);                    \
         ++__lvector_find_if_iterator) {                                       \
      if (condition_function(&(vector).arr[__lvector_find_if_iterator],        \
                             ##__VA_ARGS__) == 0) {                            \
        __lvector_find_if_item_found =                                         \
            &(vector).arr[__lvector_find_if_iterator];                         \
        break;                                                                 \
      }                                                                        \
    }                                                                          \
    __lvector_find_if_item_found;                                              \
  })

#define lvector_macro_find_if(vector, item_name, condition)                    \
  ({                                                                           \
    __typeof__(*(vector.arr)) *__lvector_macro_find_if_item_found = NULL;      \
                                                                               \
    for (size_t __lvector_macro_find_if_iterator = 0;                          \
         __lvector_macro_find_if_iterator < lvector_size(vector);              \
         ++__lvector_macro_find_if_iterator) {                                 \
      __typeof__(*(vector.arr)) *item_name =                                   \
          &(vector).arr[__lvector_macro_find_if_iterator];                     \
      ;                                                                        \
      if (condition) {                                                         \
        __lvector_macro_find_if_item_found = item_name;                        \
        break;                                                                 \
      }                                                                        \
    }                                                                          \
    __lvector_macro_find_if_item_found;                                        \
  })

#define lvector_clear(vector)                                                  \
  {                                                                            \
    if ((vector).destr != NULL) {                                              \
      lvector_foreach(item, vector) { (vector).destr(item); }                  \
    }                                                                          \
    (vector).len = 0;                                                          \
  }

#define lvector_emplace_back(vector, function, ...)                            \
  ({                                                                           \
    int __lvector_emplace_back_ret = 0;                                        \
                                                                               \
    if ((vector).len == (vector).rsize) {                                      \
      __lvector_emplace_back_ret =                                             \
          lvector_resize(vector, __lvector_max(1, (vector).rsize * 2));                  \
    }                                                                          \
    if (__lvector_emplace_back_ret == 0 && (vector).len < (vector).rsize) {    \
      memset(&(vector).arr[lvector_size(vector)], 0, sizeof(*(vector).arr));   \
      __lvector_emplace_back_ret =                                             \
          function(&(vector).arr[lvector_size(vector)], ##__VA_ARGS__);        \
      if (__lvector_emplace_back_ret >= 0) {                                   \
        ++(vector).len;                                                        \
      }                                                                        \
    }                                                                          \
    (__lvector_emplace_back_ret < 0 ? -1 : 0);                                 \
  })

#define lvector_emplace(vector, position, function, ...)                       \
  ({                                                                           \
    int __lvector_emplace_ret = -1;                                            \
    size_t __lvector_emplace_pos = (position);                                 \
                                                                               \
    if (__lvector_emplace_pos <= lvector_size(vector)) {                       \
      __lvector_emplace_ret = 0;                                               \
      if ((vector).len == (vector).rsize) {                                    \
        __lvector_emplace_ret =                                                \
            lvector_resize(vector, __lvector_max(1, (vector).rsize * 2));      \
      }                                                                        \
      if (__lvector_emplace_ret == 0) {                                        \
        __typeof__((vector).arr) __lvector_emplace_slot =                      \
            &(vector).arr[__lvector_emplace_pos];                              \
        size_t __lvector_emplace_moved =                                       \
            (lvector_size(vector) - __lvector_emplace_pos) *                   \
            lvector_type_size(vector);                                         \
        memmove(__lvector_emplace_slot + 1, __lvector_emplace_slot,            \
                __lvector_emplace_moved);                                      \
        memset(__lvector_emplace_slot, 0, lvector_type_size(vector));          \
        __lvector_emplace_ret =                                                \
            function(__lvector_emplace_slot, ##__VA_ARGS__);                   \
        if (__lvector_emplace_ret >= 0) {                                      \
          ++(vector).len;                                                      \
        } else {                                                               \
          memmove(__lvector_emplace_slot, __lvector_emplace_slot + 1,          \
                  __lvector_emplace_moved);                                    \
        }                                                                      \
      }                                                                        \
    }                                                                          \
    (__lvector_emplace_ret < 0 ? -1 : 0);                                      \
  })

#define lvector_spush_back(vector, new_item)                                   \
  ({                                                                           \
    int __lvector_spush_back_ret = 1;                                          \
                                                                               \
    lvector_for(__lvector_spush_back_iterator, vector) {                       \
      if ((vector).arr[__lvector_spush_back_iterator] == (new_item)) {         \
        __lvector_spush_back_ret = 0;                                          \
        break;                                                                 \
      }                                                                        \
    }                                                                          \
    if (__lvector_spush_back_ret == 1 &&                                       \
        lvector_push_back(vector, new_item) != 0) {                            \
      __lvector_spush_back_ret = -1;                                           \
    }                                                                          \
    __lvector_spush_back_ret;                                                  \
  })

#define lvector_foreach(item_name, vector)                                     \
  for (__typeof__((vector).arr) item_name = (vector).arr;                      \
       item_name != (vector).arr + (vector).len; ++item_name)

/* item_name is decremented before the body: never points before arr. */
#define lvector_backward_foreach(item_name, vector)                            \
  for (__typeof__((vector).arr) item_name = (vector).arr + (vector).len;       \
       item_name != (vector).arr && (--item_name, 1);)

#define lvector_for(index_name, vector)                                        \
  for (size_t index_name = 0; index_name < lvector_size(vector); ++index_name)

#define lvector_backward_for(index_name, vector)                               \
  for (ssize_t index_name = lvector_size(vector) - 1; index_name >= 0;         \
       --index_name)

#endif /* !L_VECTOR_H_ */
