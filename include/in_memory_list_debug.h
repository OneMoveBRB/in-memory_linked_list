#ifndef IN_MEMORY_LIST_DEBUG_H
#define IN_MEMORY_LIST_DEBUG_H

#include "in_memory_list.h"

#ifdef __cplusplus
extern "C" {
#endif

int  IMListWriteDot(IMList* list, const char* file_name);
void DotVizualizeList(IMList* list, const char* file_name);

#ifdef __cplusplus
}
#endif

#endif /* IN_MEMORY_LIST_DEBUG_H */
