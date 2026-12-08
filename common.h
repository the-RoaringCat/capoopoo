#ifndef COMMON_H
#define COMMON_H

#define da_append(da, item)\
    do {\
        if (da->len == da->capacity) {\
            if (da->capacity == 0) {\
                da->capacity = 64;\
            } else {\
                da->capacity *= 2;\
            }\
            da->items = realloc(da->items, da->capacity * sizeof(*da->items));\
        }\
        da->items[da->len++] = item;\
    } while (0)

#endif //COMMON_H