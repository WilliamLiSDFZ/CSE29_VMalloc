#include "vm.h"
#include "vmlib.h"

typedef struct block_header Header;
typedef struct block_footer Footer;

/**
 * The vmfree() function frees the memory space pointed to by ptr,
 * which must have been returned by a previous call to vmmalloc().
 * Otherwise, or if free(ptr) has already been called before,
 * undefined behavior occurs.
 * If ptr is NULL, no operation is performed.
 */
void vmfree(void *ptr)
{
    if (ptr == NULL || heapstart == NULL) {
        return;
    }

    Header *header = (Header *)((char *)ptr - sizeof(Header));

    if ((header->size_status & VM_BUSY) == 0)
        return;

    Header *start = header;
    size_t start_prevbusy = header->size_status & VM_PREVBUSY;
    size_t total = BLKSZ(header);

    if ((header->size_status & VM_PREVBUSY) == 0) {
        Footer *prev_footer = (Footer *)((char *)header - sizeof(Footer));
        size_t prev_size = prev_footer->size;
        Header *prev_header = (Header *)((char *)header - prev_size);

        start = prev_header;
        start_prevbusy = prev_header->size_status & VM_PREVBUSY;
        total += prev_size;
    }

    Header *next = (Header *)((char *)start + total);
    while (next->size_status != VM_ENDMARK && ((next->size_status & VM_BUSY) == 0)) {
        total += BLKSZ(next);
        next = (Header *)((char *)start + total);
    }

    start->size_status = total | start_prevbusy;
    start->size_status &= ~VM_BUSY;

    Footer *footer = (Footer *)((char *)start + total - sizeof(Footer));
    footer->size = total;

    if (next->size_status != VM_ENDMARK) {
        next->size_status &= ~VM_PREVBUSY;
    }
}