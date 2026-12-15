#include "dak_address_fabric.h"

#include <stddef.h>

struct dak_address_fabric_node {
    struct dak_address_fabric_node *first_child;
    struct dak_address_fabric_node *next_sibling;
    uint64_t physical_page;
    uint64_t flags;
    uint16_t component;
    uint8_t mapped;
    uint8_t reserved;
};

static uint64_t physical_mask(uint8_t bits)
{
    return ((UINT64_C(1) << bits) - UINT64_C(1)) &
        ~(uint64_t)DAK_ADDRESS_FABRIC_OFFSET_MASK;
}

static void initialize_node(
    dak_address_fabric_node *node,
    uint16_t component
)
{
    node->first_child = NULL;
    node->next_sibling = NULL;
    node->physical_page = 0u;
    node->flags = 0u;
    node->component = component;
    node->mapped = 0u;
    node->reserved = 0u;
}

static int valid_path(const dak_address_path *path, int require_page_base)
{
    if (path == NULL || path->offset > DAK_ADDRESS_FABRIC_OFFSET_MASK ||
        (require_page_base != 0 && path->offset != 0u)) {
        return 0;
    }

    for (uint32_t depth = 0u; depth < DAK_ADDRESS_FABRIC_LEVELS; ++depth) {
        if (path->index[depth] >= DAK_ADDRESS_FABRIC_FANOUT) return 0;
    }
    return 1;
}

static int valid_flags(uint64_t flags)
{
    const uint64_t permissions = flags & DAK_ADDRESS_PERMISSION_MASK;

    if ((flags & ~DAK_ADDRESS_FLAGS_MASK) != 0u || permissions == 0u) return 0;
    if ((permissions & (DAK_ADDRESS_WRITE | DAK_ADDRESS_EXEC)) ==
        (DAK_ADDRESS_WRITE | DAK_ADDRESS_EXEC)) return 0;
    return 1;
}

static dak_address_fabric_status allocate_node(
    dak_address_fabric *fabric,
    uint16_t component,
    dak_address_fabric_node **result
)
{
    dak_address_fabric_node *node;

    if (fabric == NULL || result == NULL || fabric->ops.allocate_node == NULL) {
        return DAK_ADDRESS_FABRIC_INVALID_ARGUMENT;
    }
    if (fabric->node_count >= fabric->node_limit) {
        return DAK_ADDRESS_FABRIC_OUT_OF_MEMORY;
    }

    node = fabric->ops.allocate_node(
        fabric->ops.context,
        sizeof(*node),
        _Alignof(dak_address_fabric_node)
    );
    if (node == NULL) return DAK_ADDRESS_FABRIC_OUT_OF_MEMORY;

    initialize_node(node, component);
    ++fabric->node_count;
    *result = node;
    return DAK_ADDRESS_FABRIC_OK;
}

static void release_node(
    dak_address_fabric *fabric,
    dak_address_fabric_node *node
)
{
    if (fabric == NULL || node == NULL) return;
    fabric->ops.release_node(fabric->ops.context, node);
    if (fabric->node_count != 0u) --fabric->node_count;
}

static dak_address_fabric_node *find_child(
    dak_address_fabric_node *parent,
    uint16_t component,
    int *duplicate
)
{
    dak_address_fabric_node *found = NULL;

    if (duplicate != NULL) *duplicate = 0;
    for (dak_address_fabric_node *child = parent->first_child;
         child != NULL; child = child->next_sibling) {
        if (child->component != component) continue;
        if (found != NULL) {
            if (duplicate != NULL) *duplicate = 1;
            return NULL;
        }
        found = child;
    }
    return found;
}

static void release_detached_chain(
    dak_address_fabric *fabric,
    dak_address_fabric_node *first
)
{
    while (first != NULL) {
        dak_address_fabric_node *next = first->first_child;
        release_node(fabric, first);
        first = next;
    }
}

static void remove_child(
    dak_address_fabric_node *parent,
    dak_address_fabric_node *target
)
{
    dak_address_fabric_node **link = &parent->first_child;

    while (*link != NULL && *link != target) {
        link = &(*link)->next_sibling;
    }
    if (*link == target) *link = target->next_sibling;
}

static int node_is_empty(const dak_address_fabric_node *node)
{
    return node->mapped == 0u && node->first_child == NULL;
}

static void destroy_subtree(
    dak_address_fabric *fabric,
    dak_address_fabric_node *root
)
{
    typedef struct traversal_frame {
        dak_address_fabric_node *node;
        dak_address_fabric_node *next_child;
    } traversal_frame;

    traversal_frame stack[DAK_ADDRESS_FABRIC_LEVELS + 1u];
    uint32_t depth = 0u;

    if (root == NULL) return;
    stack[0].node = root;
    stack[0].next_child = root->first_child;

    for (;;) {
        if (stack[depth].next_child != NULL) {
            dak_address_fabric_node *child = stack[depth].next_child;
            stack[depth].next_child = child->next_sibling;
            if (depth >= DAK_ADDRESS_FABRIC_LEVELS) return;
            ++depth;
            stack[depth].node = child;
            stack[depth].next_child = child->first_child;
            continue;
        }

        release_node(fabric, stack[depth].node);
        if (depth == 0u) break;
        --depth;
    }
}

static dak_address_fabric_status locate_leaf(
    const dak_address_fabric *fabric,
    const dak_address_path *path,
    dak_address_fabric_node **leaf,
    dak_address_fabric_node *parents[DAK_ADDRESS_FABRIC_LEVELS]
)
{
    dak_address_fabric_node *current;

    if (fabric == NULL || fabric->initialized == 0u || fabric->root == NULL ||
        leaf == NULL || !valid_path(path, 0)) {
        return DAK_ADDRESS_FABRIC_INVALID_PATH;
    }

    current = fabric->root;
    for (uint32_t depth = 0u; depth < DAK_ADDRESS_FABRIC_LEVELS; ++depth) {
        int duplicate = 0;
        dak_address_fabric_node *child = find_child(
            current, path->index[depth], &duplicate
        );
        if (duplicate != 0) return DAK_ADDRESS_FABRIC_CORRUPT;
        if (child == NULL) return DAK_ADDRESS_FABRIC_NOT_MAPPED;
        if (parents != NULL) parents[depth] = current;
        current = child;
    }

    *leaf = current;
    return DAK_ADDRESS_FABRIC_OK;
}

dak_address_fabric_status dak_address_fabric_init(
    dak_address_fabric *fabric,
    uint8_t physical_address_bits,
    uint64_t node_limit,
    const dak_address_fabric_ops *ops
)
{
    dak_address_fabric_node *root = NULL;
    dak_address_fabric_status status;

    if (fabric == NULL || ops == NULL || ops->allocate_node == NULL ||
        ops->release_node == NULL || physical_address_bits < 32u ||
        physical_address_bits > 63u || node_limit == 0u ||
        fabric->initialized != 0u ||
        fabric->root != NULL) {
        return DAK_ADDRESS_FABRIC_INVALID_ARGUMENT;
    }

    fabric->physical_address_bits = physical_address_bits;
    fabric->physical_address_mask = physical_mask(physical_address_bits);
    fabric->mapping_count = 0u;
    fabric->node_count = 0u;
    fabric->node_limit = node_limit;
    fabric->ops = *ops;

    status = allocate_node(fabric, UINT16_MAX, &root);
    if (status != DAK_ADDRESS_FABRIC_OK) {
        fabric->physical_address_bits = 0u;
        fabric->physical_address_mask = 0u;
        fabric->node_limit = 0u;
        fabric->ops.context = NULL;
        fabric->ops.allocate_node = NULL;
        fabric->ops.release_node = NULL;
        return status;
    }

    fabric->root = root;
    fabric->initialized = 1u;
    return DAK_ADDRESS_FABRIC_OK;
}

void dak_address_fabric_destroy(dak_address_fabric *fabric)
{
    if (fabric == NULL || fabric->initialized == 0u || fabric->root == NULL) {
        return;
    }

    destroy_subtree(fabric, fabric->root);
    fabric->root = NULL;
    fabric->physical_address_mask = 0u;
    fabric->mapping_count = 0u;
    fabric->node_count = 0u;
    fabric->node_limit = 0u;
    fabric->physical_address_bits = 0u;
    fabric->initialized = 0u;
    fabric->ops.context = NULL;
    fabric->ops.allocate_node = NULL;
    fabric->ops.release_node = NULL;
}

dak_address_fabric_status dak_address_fabric_map(
    dak_address_fabric *fabric,
    const dak_address_path *path,
    uint64_t physical_address,
    uint64_t flags
)
{
    dak_address_fabric_node *current;

    if (fabric == NULL || fabric->initialized == 0u || fabric->root == NULL) {
        return DAK_ADDRESS_FABRIC_INVALID_ARGUMENT;
    }
    if (!valid_path(path, 1)) return DAK_ADDRESS_FABRIC_INVALID_PATH;
    if ((physical_address & DAK_ADDRESS_FABRIC_OFFSET_MASK) != 0u ||
        (physical_address & ~fabric->physical_address_mask) != 0u) {
        return DAK_ADDRESS_FABRIC_INVALID_ADDRESS;
    }
    if (!valid_flags(flags)) return DAK_ADDRESS_FABRIC_INVALID_FLAGS;

    current = fabric->root;
    for (uint32_t depth = 0u; depth < DAK_ADDRESS_FABRIC_LEVELS; ++depth) {
        int duplicate = 0;
        dak_address_fabric_node *child = find_child(
            current, path->index[depth], &duplicate
        );
        if (duplicate != 0) return DAK_ADDRESS_FABRIC_CORRUPT;
        if (child != NULL) {
            current = child;
            continue;
        }

        /* Build the missing suffix off-tree; publish it only when complete. */
        dak_address_fabric_node *first_new = NULL;
        dak_address_fabric_node *last_new = NULL;
        for (uint32_t new_depth = depth;
             new_depth < DAK_ADDRESS_FABRIC_LEVELS; ++new_depth) {
            dak_address_fabric_node *created = NULL;
            dak_address_fabric_status status = allocate_node(
                fabric, path->index[new_depth], &created
            );
            if (status != DAK_ADDRESS_FABRIC_OK) {
                release_detached_chain(fabric, first_new);
                return status;
            }
            if (last_new == NULL) {
                first_new = created;
            } else {
                last_new->first_child = created;
            }
            last_new = created;
        }

        first_new->next_sibling = current->first_child;
        current->first_child = first_new;
        current = last_new;
        break;
    }

    if (current->mapped != 0u) return DAK_ADDRESS_FABRIC_ALREADY_MAPPED;
    current->physical_page = physical_address;
    current->flags = flags;
    current->mapped = 1u;
    ++fabric->mapping_count;
    return DAK_ADDRESS_FABRIC_OK;
}

dak_address_fabric_status dak_address_fabric_unmap(
    dak_address_fabric *fabric,
    const dak_address_path *path
)
{
    dak_address_fabric_node *parents[DAK_ADDRESS_FABRIC_LEVELS];
    dak_address_fabric_node *leaf = NULL;
    dak_address_fabric_status status;

    if (fabric == NULL || fabric->initialized == 0u || fabric->root == NULL) {
        return DAK_ADDRESS_FABRIC_INVALID_ARGUMENT;
    }
    if (!valid_path(path, 1)) return DAK_ADDRESS_FABRIC_INVALID_PATH;

    status = locate_leaf(fabric, path, &leaf, parents);
    if (status != DAK_ADDRESS_FABRIC_OK) return status;
    if (leaf->mapped == 0u) return DAK_ADDRESS_FABRIC_NOT_MAPPED;

    leaf->mapped = 0u;
    leaf->physical_page = 0u;
    leaf->flags = 0u;
    --fabric->mapping_count;

    for (uint32_t depth = DAK_ADDRESS_FABRIC_LEVELS; depth > 0u; --depth) {
        dak_address_fabric_node *node = depth == DAK_ADDRESS_FABRIC_LEVELS
            ? leaf : parents[depth];
        dak_address_fabric_node *parent = parents[depth - 1u];
        if (!node_is_empty(node)) break;
        remove_child(parent, node);
        release_node(fabric, node);
    }

    return DAK_ADDRESS_FABRIC_OK;
}

dak_address_fabric_status dak_address_fabric_protect(
    dak_address_fabric *fabric,
    const dak_address_path *path,
    uint64_t flags
)
{
    dak_address_fabric_node *leaf = NULL;
    dak_address_fabric_status status;

    if (fabric == NULL || fabric->initialized == 0u || fabric->root == NULL) {
        return DAK_ADDRESS_FABRIC_INVALID_ARGUMENT;
    }
    if (!valid_path(path, 1)) return DAK_ADDRESS_FABRIC_INVALID_PATH;
    if (!valid_flags(flags)) return DAK_ADDRESS_FABRIC_INVALID_FLAGS;

    status = locate_leaf(fabric, path, &leaf, NULL);
    if (status != DAK_ADDRESS_FABRIC_OK) return status;
    if (leaf->mapped == 0u) return DAK_ADDRESS_FABRIC_NOT_MAPPED;
    leaf->flags = flags;
    return DAK_ADDRESS_FABRIC_OK;
}

dak_address_fabric_status dak_address_fabric_translate(
    const dak_address_fabric *fabric,
    const dak_address_path *path,
    uint64_t *physical_address,
    uint64_t *effective_flags
)
{
    dak_address_fabric_node *leaf = NULL;
    dak_address_fabric_status status;

    if (fabric == NULL || fabric->initialized == 0u || fabric->root == NULL ||
        physical_address == NULL) {
        return DAK_ADDRESS_FABRIC_INVALID_ARGUMENT;
    }
    if (!valid_path(path, 0)) return DAK_ADDRESS_FABRIC_INVALID_PATH;

    status = locate_leaf(fabric, path, &leaf, NULL);
    if (status != DAK_ADDRESS_FABRIC_OK) return status;
    if (leaf->mapped == 0u) return DAK_ADDRESS_FABRIC_NOT_MAPPED;

    *physical_address = leaf->physical_page | (uint64_t)path->offset;
    if (effective_flags != NULL) *effective_flags = leaf->flags;
    return DAK_ADDRESS_FABRIC_OK;
}
