#include "vm.h"
#include "vmlib.h"

typedef struct block_header Header;
typedef struct block_footer Footer;

void *vmalloc(size_t size) {
    if (size == 0 || heapstart == NULL) {
        return NULL;
    }

    size_t needed = size + sizeof(Header) + sizeof(Header);
    needed = ROUND_UP(needed, BLKALIGN);

    Header *best_block = NULL;
    size_t best_size = 0;

    for (Header *current_head = heapstart; current_head->size_status != VM_ENDMARK; current_head = (Header *) ((char *) current_head + BLKSZ(current_head))) {
        size_t current_size = BLKSZ(current_head);
        int is_busy = (current_head->size_status & VM_BUSY) ? 1 : 0;

        if (!is_busy && current_size >= needed) {
            if (best_block == NULL || current_size < best_size) {
                best_block = current_head;
                best_size = current_size;
                if (best_size == needed)
                    break;
            }
        }
    }

    if (best_block == NULL)
        return NULL;

    size_t block_size = BLKSZ(best_block);
    size_t prev_busy_bit = best_block->size_status & VM_PREVBUSY;
    size_t remainder = block_size - needed;

    Footer *footer;

    if (remainder >= (sizeof(Header) + sizeof(Footer))) { //enough space for split
        best_block->size_status = needed | prev_busy_bit | VM_BUSY;
        footer = (Footer *) ((char *) best_block + needed - sizeof(Footer));
        footer->size = needed;

        Header *free_block_header = (Header *) ((char *) best_block + needed);
        free_block_header->size_status = remainder | VM_PREVBUSY;
        free_block_header->size_status &= ~VM_BUSY;

        footer = (Footer *) ((char *) free_block_header + remainder - sizeof(Footer));
        footer->size = remainder;

        Header *next = (Header *) ((char *) free_block_header + remainder);
        if (next->size_status != VM_ENDMARK) {
            next->size_status &= ~VM_PREVBUSY;
        }
    } else {
        best_block->size_status = block_size | prev_busy_bit | VM_BUSY;
        footer = (Footer *) ((char *) best_block + block_size - sizeof(Footer));
        footer->size = block_size;

        Header *next = (Header *) ((char *) best_block + block_size);
        if (next->size_status != VM_ENDMARK) {
            next->size_status |= VM_PREVBUSY;
        }
    }

    return (void *) ((char *) best_block + sizeof(Header));
}
