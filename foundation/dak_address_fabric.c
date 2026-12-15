#include "dak_address_fabric.h"

#include <stddef.h>

#define DAK_ADDRESS_NODE_BRANCH 1u
#define DAK_ADDRESS_NODE_LEAF 2u

struct dak_address_fabric_node;
typedef struct dak_address_fabric_branch {
    struct dak_address_fabric_node *first_child;
    uint16_t depth;
    uint16_t reserved;
} dak_address_fabric_branch;

typedef struct dak_address_fabric_leaf {
    uint16_t index[DAK_ADDRESS_FABRIC_LEVELS];
    uint64_t physical_page;
    uint64_t flags;
    uint64_t binding;
} dak_address_fabric_leaf;

struct dak_address_fabric_node {
    struct dak_address_fabric_node *next_sibling;
    uint16_t edge_component;
    uint8_t kind;
    uint8_t reserved[5];
    union {
        dak_address_fabric_branch branch;
        dak_address_fabric_leaf leaf;
    } data;
};

static uint64_t physical_mask(uint8_t bits)
{
    return ((UINT64_C(1) << bits) - UINT64_C(1)) &
        ~(uint64_t)DAK_ADDRESS_FABRIC_OFFSET_MASK;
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
    uint8_t kind,
    dak_address_fabric_node **result
)
{
    dak_address_fabric_node *node;
    if (fabric == NULL || result == NULL || fabric->ops.allocate_node == NULL ||
        fabric->ops.release_node == NULL) {
        return DAK_ADDRESS_FABRIC_INVALID_ARGUMENT;
    }
    if (fabric->node_count >= fabric->node_limit) {
        return DAK_ADDRESS_FABRIC_OUT_OF_MEMORY;
    }
    node = fabric->ops.allocate_node(
        fabric->ops.context, sizeof(*node), _Alignof(dak_address_fabric_node)
    );
    if (node == NULL) return DAK_ADDRESS_FABRIC_OUT_OF_MEMORY;

    node->next_sibling = NULL;
    node->edge_component = UINT16_MAX;
    node->kind = kind;
    for (uint32_t i = 0u; i < sizeof(node->reserved); ++i) node->reserved[i] = 0u;
    if (kind == DAK_ADDRESS_NODE_BRANCH) {
        node->data.branch.first_child = NULL;
        node->data.branch.depth = 0u;
        node->data.branch.reserved = 0u;
    } else if (kind == DAK_ADDRESS_NODE_LEAF) {
        for (uint32_t i = 0u; i < DAK_ADDRESS_FABRIC_LEVELS; ++i)
            node->data.leaf.index[i] = 0u;
        node->data.leaf.physical_page = 0u;
        node->data.leaf.flags = 0u;
        node->data.leaf.binding = 0u;
    } else {
        fabric->ops.release_node(fabric->ops.context, node);
        return DAK_ADDRESS_FABRIC_INVALID_ARGUMENT;
    }
    ++fabric->node_count;
    *result = node;
    return DAK_ADDRESS_FABRIC_OK;
}

static void release_node(dak_address_fabric *fabric, dak_address_fabric_node *node)
{
    if (fabric == NULL || node == NULL) return;
    fabric->ops.release_node(fabric->ops.context, node);
    if (fabric->node_count != 0u) --fabric->node_count;
}

static void initialize_leaf(
    dak_address_fabric_node *node,
    const dak_address_path *path,
    uint64_t physical_page,
    uint64_t flags,
    uint64_t binding
)
{
    for (uint32_t i = 0u; i < DAK_ADDRESS_FABRIC_LEVELS; ++i)
        node->data.leaf.index[i] = path->index[i];
    node->data.leaf.physical_page = physical_page;
    node->data.leaf.flags = flags;
    node->data.leaf.binding = binding;
}

static int leaf_matches(
    const dak_address_fabric_leaf *leaf,
    const dak_address_path *path
)
{
    for (uint32_t i = 0u; i < DAK_ADDRESS_FABRIC_LEVELS; ++i) {
        if (leaf->index[i] != path->index[i]) return 0;
    }
    return 1;
}

static dak_address_fabric_node **find_child_link(
    dak_address_fabric_node *branch,
    uint16_t component
)
{
    dak_address_fabric_node **link = &branch->data.branch.first_child;
    while (*link != NULL && (*link)->edge_component < component)
        link = &(*link)->next_sibling;
    if (*link == NULL || (*link)->edge_component != component) return NULL;
    return link;
}


static uint32_t count_children(
    const dak_address_fabric_node *branch,
    dak_address_fabric_node **only_child
)
{
    uint32_t count = 0u;
    dak_address_fabric_node *only = NULL;
    for (dak_address_fabric_node *child = branch->data.branch.first_child;
         child != NULL; child = child->next_sibling) {
        only = child;
        ++count;
        if (count > 1u) break;
    }
    if (only_child != NULL) *only_child = count == 1u ? only : NULL;
    return count;
}

/*
 * The tree is path-compressed. branch.depth is the first component at which
 * children differ; edge_component is the parent's component selecting this
 * branch. A leaf carries the complete key, so lookup verifies all 128 fields.
 */
static dak_address_fabric_node *find_leaf(
    const dak_address_fabric *fabric,
    const dak_address_path *path,
    dak_address_fabric_node ***leaf_link_out,
    dak_address_fabric_node ***branch_links_out,
    dak_address_fabric_node **branches_out,
    uint32_t *branch_count_out
)
{
    dak_address_fabric_node **link;
    dak_address_fabric_node *node;
    uint32_t branch_count = 0u;

    if (leaf_link_out != NULL) *leaf_link_out = NULL;
    if (branch_count_out != NULL) *branch_count_out = 0u;
    if (fabric == NULL || fabric->initialized == 0u || !valid_path(path, 0))
        return NULL;

    link = (dak_address_fabric_node **)&fabric->root;
    node = *link;
    while (node != NULL && node->kind == DAK_ADDRESS_NODE_BRANCH) {
        const uint16_t depth = node->data.branch.depth;
        if (depth >= DAK_ADDRESS_FABRIC_LEVELS ||
            branch_count >= DAK_ADDRESS_FABRIC_LEVELS) return NULL;
        if (branch_links_out != NULL) branch_links_out[branch_count] = link;
        if (branches_out != NULL) branches_out[branch_count] = node;
        ++branch_count;
        link = find_child_link(node, path->index[depth]);
        if (link == NULL) {
            if (branch_count_out != NULL) *branch_count_out = branch_count;
            return NULL;
        }
        node = *link;
    }

    if (branch_count_out != NULL) *branch_count_out = branch_count;
    if (node == NULL || node->kind != DAK_ADDRESS_NODE_LEAF ||
        !leaf_matches(&node->data.leaf, path)) return NULL;
    if (leaf_link_out != NULL) *leaf_link_out = link;
    return node;
}

static void destroy_subtree(
    dak_address_fabric *fabric,
    dak_address_fabric_node *node,
    uint32_t depth
)
{
    if (node == NULL || depth > DAK_ADDRESS_FABRIC_LEVELS) return;
    if (node->kind == DAK_ADDRESS_NODE_BRANCH) {
        dak_address_fabric_node *child = node->data.branch.first_child;
        while (child != NULL) {
            dak_address_fabric_node *next = child->next_sibling;
            child->next_sibling = NULL;
            destroy_subtree(fabric, child, depth + 1u);
            child = next;
        }
    }
    release_node(fabric, node);
}

dak_address_fabric_status dak_address_fabric_init(
    dak_address_fabric *fabric,
    uint8_t physical_address_bits,
    uint64_t node_limit,
    const dak_address_fabric_ops *ops
)
{
    if (fabric == NULL || ops == NULL || ops->allocate_node == NULL ||
        ops->release_node == NULL || physical_address_bits < 32u ||
        physical_address_bits > 63u || node_limit == 0u ||
        fabric->initialized != 0u || fabric->root != NULL) {
        return DAK_ADDRESS_FABRIC_INVALID_ARGUMENT;
    }
    fabric->root = NULL;
    fabric->physical_address_bits = physical_address_bits;
    fabric->physical_address_mask = physical_mask(physical_address_bits);
    fabric->mapping_count = 0u;
    fabric->node_count = 0u;
    fabric->node_limit = node_limit;
    fabric->ops = *ops;
    fabric->initialized = 1u;
    for (uint32_t i = 0u; i < sizeof(fabric->reserved); ++i) fabric->reserved[i] = 0u;
    return DAK_ADDRESS_FABRIC_OK;
}

void dak_address_fabric_destroy(dak_address_fabric *fabric)
{
    if (fabric == NULL || fabric->initialized == 0u) return;
    destroy_subtree(fabric, fabric->root, 0u);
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

static dak_address_fabric_node *first_leaf(dak_address_fabric_node *node)
{
    while (node != NULL && node->kind == DAK_ADDRESS_NODE_BRANCH) {
        node = node->data.branch.first_child;
    }
    return node != NULL && node->kind == DAK_ADDRESS_NODE_LEAF ? node : NULL;
}

dak_address_fabric_status dak_address_fabric_map_bound(
    dak_address_fabric *fabric,
    const dak_address_path *path,
    uint64_t physical_address,
    uint64_t flags,
    uint64_t binding
)
{
    dak_address_fabric_node *candidate;
    dak_address_fabric_node *missing_branch = NULL;
    dak_address_fabric_node **link;
    dak_address_fabric_node *node;
    uint32_t common = 0u;

    if (fabric == NULL || fabric->initialized == 0u)
        return DAK_ADDRESS_FABRIC_INVALID_ARGUMENT;
    if (!valid_path(path, 1)) return DAK_ADDRESS_FABRIC_INVALID_PATH;
    if ((physical_address & DAK_ADDRESS_FABRIC_OFFSET_MASK) != 0u ||
        (physical_address & ~fabric->physical_address_mask) != 0u)
        return DAK_ADDRESS_FABRIC_INVALID_ADDRESS;
    if (!valid_flags(flags)) return DAK_ADDRESS_FABRIC_INVALID_FLAGS;

    if (fabric->root == NULL) {
        dak_address_fabric_node *leaf = NULL;
        dak_address_fabric_status status = allocate_node(
            fabric, DAK_ADDRESS_NODE_LEAF, &leaf
        );
        if (status != DAK_ADDRESS_FABRIC_OK) return status;
        initialize_leaf(leaf, path, physical_address, flags, binding);
        leaf->edge_component = UINT16_MAX;
        fabric->root = leaf;
        ++fabric->mapping_count;
        return DAK_ADDRESS_FABRIC_OK;
    }

    /* Pick the existing candidate leaf; a missing branch edge falls back to
       the first leaf below that branch so the full key can find an earlier split. */
    node = fabric->root;
    while (node != NULL && node->kind == DAK_ADDRESS_NODE_BRANCH) {
        const uint16_t depth = node->data.branch.depth;
        if (depth >= DAK_ADDRESS_FABRIC_LEVELS)
            return DAK_ADDRESS_FABRIC_CORRUPT;
        dak_address_fabric_node **child_link = find_child_link(
            node, path->index[depth]
        );
        if (child_link == NULL) {
            missing_branch = node;
            node = first_leaf(node->data.branch.first_child);
            break;
        }
        node = *child_link;
    }
    candidate = node;
    if (candidate == NULL || candidate->kind != DAK_ADDRESS_NODE_LEAF)
        return DAK_ADDRESS_FABRIC_CORRUPT;

    while (common < DAK_ADDRESS_FABRIC_LEVELS &&
           candidate->data.leaf.index[common] == path->index[common]) {
        ++common;
    }
    if (common == DAK_ADDRESS_FABRIC_LEVELS)
        return DAK_ADDRESS_FABRIC_ALREADY_MAPPED;

    if (missing_branch != NULL && common == missing_branch->data.branch.depth) {
        dak_address_fabric_node *leaf = NULL;
        dak_address_fabric_status status = allocate_node(
            fabric, DAK_ADDRESS_NODE_LEAF, &leaf
        );
        if (status != DAK_ADDRESS_FABRIC_OK) return status;
        initialize_leaf(leaf, path, physical_address, flags, binding);
        leaf->edge_component = path->index[common];
        dak_address_fabric_node **insert = &missing_branch->data.branch.first_child;
        while (*insert != NULL && (*insert)->edge_component < leaf->edge_component)
            insert = &(*insert)->next_sibling;
        leaf->next_sibling = *insert;
        *insert = leaf;
        ++fabric->mapping_count;
        return DAK_ADDRESS_FABRIC_OK;
    }

    /* Find the canonical insertion point. Branch depths are strictly
       increasing, so every branch before 'common' is on the candidate path. */
    link = &fabric->root;
    node = *link;
    while (node != NULL && node->kind == DAK_ADDRESS_NODE_BRANCH &&
           node->data.branch.depth < common) {
        const uint16_t depth = node->data.branch.depth;
        dak_address_fabric_node **child_link = find_child_link(
            node, path->index[depth]
        );
        if (child_link == NULL) return DAK_ADDRESS_FABRIC_CORRUPT;
        link = child_link;
        node = *link;
    }
    if (node == NULL || (node->kind != DAK_ADDRESS_NODE_BRANCH &&
                         node->kind != DAK_ADDRESS_NODE_LEAF))
        return DAK_ADDRESS_FABRIC_CORRUPT;

    dak_address_fabric_node *branch = NULL;
    dak_address_fabric_node *new_leaf = NULL;
    dak_address_fabric_status status = allocate_node(
        fabric, DAK_ADDRESS_NODE_BRANCH, &branch
    );
    if (status != DAK_ADDRESS_FABRIC_OK) return status;
    status = allocate_node(fabric, DAK_ADDRESS_NODE_LEAF, &new_leaf);
    if (status != DAK_ADDRESS_FABRIC_OK) {
        release_node(fabric, branch);
        return status;
    }

    /* Publish only after both metadata nodes exist. */
    const uint16_t old_edge = node->edge_component;
    dak_address_fabric_node *old_next = node->next_sibling;
    branch->edge_component = old_edge;
    branch->data.branch.depth = (uint16_t)common;
    branch->next_sibling = old_next;

    initialize_leaf(new_leaf, path, physical_address, flags, binding);
    new_leaf->edge_component = path->index[common];
    node->edge_component = candidate->data.leaf.index[common];
    node->next_sibling = NULL;
    new_leaf->next_sibling = NULL;
    if (node->edge_component < new_leaf->edge_component) {
        branch->data.branch.first_child = node;
        node->next_sibling = new_leaf;
    } else {
        branch->data.branch.first_child = new_leaf;
        new_leaf->next_sibling = node;
    }
    *link = branch;
    ++fabric->mapping_count;
    return DAK_ADDRESS_FABRIC_OK;
}

dak_address_fabric_status dak_address_fabric_map(
    dak_address_fabric *fabric,
    const dak_address_path *path,
    uint64_t physical_address,
    uint64_t flags
)
{
    return dak_address_fabric_map_bound(fabric, path, physical_address, flags, 0u);
}

dak_address_fabric_status dak_address_fabric_unmap(
    dak_address_fabric *fabric,
    const dak_address_path *path
)
{
    dak_address_fabric_node **leaf_link = NULL;
    dak_address_fabric_node **branch_links[DAK_ADDRESS_FABRIC_LEVELS];
    dak_address_fabric_node *branches[DAK_ADDRESS_FABRIC_LEVELS];
    uint32_t branch_count = 0u;
    dak_address_fabric_node *leaf;

    if (fabric == NULL || fabric->initialized == 0u) return DAK_ADDRESS_FABRIC_INVALID_ARGUMENT;
    if (!valid_path(path, 1)) return DAK_ADDRESS_FABRIC_INVALID_PATH;
    leaf = find_leaf(fabric, path, &leaf_link, branch_links, branches, &branch_count);
    if (leaf == NULL || leaf_link == NULL) return DAK_ADDRESS_FABRIC_NOT_MAPPED;

    *leaf_link = leaf->next_sibling;
    release_node(fabric, leaf);
    --fabric->mapping_count;

    while (branch_count != 0u) {
        const uint32_t i = branch_count - 1u;
        dak_address_fabric_node *branch = branches[i];
        dak_address_fabric_node **branch_link = branch_links[i];
        dak_address_fabric_node *only_child = NULL;
        const uint32_t children = count_children(branch, &only_child);
        if (children > 1u) break;
        if (children == 1u) {
            /* The replacement inherits the removed branch's incoming edge. */
            only_child->edge_component = branch->edge_component;
            only_child->next_sibling = branch->next_sibling;
            *branch_link = only_child;
        } else {
            *branch_link = branch->next_sibling;
        }
        release_node(fabric, branch);
        --branch_count;
    }
    return DAK_ADDRESS_FABRIC_OK;
}

dak_address_fabric_status dak_address_fabric_protect(
    dak_address_fabric *fabric,
    const dak_address_path *path,
    uint64_t flags
)
{
    if (fabric == NULL || fabric->initialized == 0u) return DAK_ADDRESS_FABRIC_INVALID_ARGUMENT;
    if (!valid_path(path, 1)) return DAK_ADDRESS_FABRIC_INVALID_PATH;
    if (!valid_flags(flags)) return DAK_ADDRESS_FABRIC_INVALID_FLAGS;
    dak_address_fabric_node *leaf = find_leaf(fabric, path, NULL, NULL, NULL, NULL);
    if (leaf == NULL) return DAK_ADDRESS_FABRIC_NOT_MAPPED;
    leaf->data.leaf.flags = flags;
    return DAK_ADDRESS_FABRIC_OK;
}

dak_address_fabric_status dak_address_fabric_lookup(
    const dak_address_fabric *fabric,
    const dak_address_path *path,
    uint64_t *physical_address,
    uint64_t *effective_flags,
    uint64_t *binding
)
{
    if (fabric == NULL || fabric->initialized == 0u || physical_address == NULL)
        return DAK_ADDRESS_FABRIC_INVALID_ARGUMENT;
    if (!valid_path(path, 0)) return DAK_ADDRESS_FABRIC_INVALID_PATH;
    dak_address_fabric_node *leaf = find_leaf(fabric, path, NULL, NULL, NULL, NULL);
    if (leaf == NULL) return DAK_ADDRESS_FABRIC_NOT_MAPPED;
    *physical_address = leaf->data.leaf.physical_page | (uint64_t)path->offset;
    if (effective_flags != NULL) *effective_flags = leaf->data.leaf.flags;
    if (binding != NULL) *binding = leaf->data.leaf.binding;
    return DAK_ADDRESS_FABRIC_OK;
}

dak_address_fabric_status dak_address_fabric_translate(
    const dak_address_fabric *fabric,
    const dak_address_path *path,
    uint64_t *physical_address,
    uint64_t *effective_flags
)
{
    return dak_address_fabric_lookup(fabric, path, physical_address, effective_flags, NULL);
}
