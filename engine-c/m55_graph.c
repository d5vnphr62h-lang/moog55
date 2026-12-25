#include "m55_graph.h"

#include <limits.h>

static size_t find_port_index(const m55_graph_port_t *ports, size_t count, uint16_t id)
{
    size_t i;
    for (i = 0u; i < count; ++i) {
        if (ports[i].port_id == id) return i;
    }
    return count;
}

static size_t find_module_index(const m55_graph_workspace_t *ws, size_t count, uint16_t id)
{
    size_t i;
    for (i = 0u; i < count; ++i) {
        if (ws->module_ids[i] == id) return i;
    }
    return count;
}

static int edge_pair_seen_before(
    const m55_graph_edge_t *edges,
    size_t edge_index,
    uint16_t src_module,
    uint16_t dst_module,
    const m55_graph_port_t *ports,
    size_t port_count)
{
    size_t i;
    for (i = 0u; i < edge_index; ++i) {
        size_t src_index = find_port_index(ports, port_count, edges[i].src_port_id);
        size_t dst_index = find_port_index(ports, port_count, edges[i].dst_port_id);
        if (src_index < port_count && dst_index < port_count &&
            ports[src_index].module_id == src_module &&
            ports[dst_index].module_id == dst_module) return 1;
    }
    return 0;
}

static int edge_less(
    const m55_graph_edge_t *a,
    const m55_graph_edge_t *b,
    const m55_graph_port_t *ports,
    size_t port_count)
{
    size_t as = find_port_index(ports, port_count, a->src_port_id);
    size_t ad = find_port_index(ports, port_count, a->dst_port_id);
    size_t bs = find_port_index(ports, port_count, b->src_port_id);
    size_t bd = find_port_index(ports, port_count, b->dst_port_id);
    uint16_t asm_id = ports[as].module_id;
    uint16_t adm_id = ports[ad].module_id;
    uint16_t bsm_id = ports[bs].module_id;
    uint16_t bdm_id = ports[bd].module_id;

    if (asm_id != bsm_id) return asm_id < bsm_id;
    if (adm_id != bdm_id) return adm_id < bdm_id;
    if (a->src_port_id != b->src_port_id) return a->src_port_id < b->src_port_id;
    return a->dst_port_id < b->dst_port_id;
}

static void sort_edges(
    m55_graph_edge_t *edges,
    size_t count,
    const m55_graph_port_t *ports,
    size_t port_count)
{
    size_t i;
    for (i = 1u; i < count; ++i) {
        m55_graph_edge_t value = edges[i];
        size_t j = i;
        while (j > 0u && edge_less(&value, &edges[j - 1u], ports, port_count)) {
            edges[j] = edges[j - 1u];
            --j;
        }
        edges[j] = value;
    }
}

static m55_graph_error_t fail_at(m55_graph_plan_t *plan, m55_graph_error_t error, size_t cable_index)
{
    if (plan != NULL && cable_index <= UINT16_MAX) {
        plan->error_cable_index = (uint16_t)cable_index;
    }
    return error;
}

m55_graph_error_t m55_graph_validate_and_plan(
    const m55_graph_port_t *ports,
    size_t port_count,
    const m55_graph_cable_t *cables,
    size_t cable_count,
    const m55_graph_options_t *options,
    m55_graph_workspace_t *workspace,
    m55_graph_plan_t *plan)
{
    size_t i;
    size_t module_count = 0u;
    size_t edge_count = 0u;
    size_t required_edges;

    if (plan != NULL) {
        plan->module_count = 0u;
        plan->edge_count = 0u;
        plan->error_cable_index = UINT16_MAX;
    }
    if (options == NULL || options->max_cables > M55_MAX_CABLES)
        return M55_GRAPH_ERR_INVALID_OPTIONS;
    if (plan == NULL || workspace == NULL || ports == NULL)
        return M55_GRAPH_ERR_NULL_POINTER;
    if (port_count == 0u) return M55_GRAPH_ERR_INVALID_REGISTRY;

    if (workspace->module_ids == NULL || workspace->module_order == NULL ||
        workspace->indegree == NULL || workspace->module_emitted == NULL ||
        workspace->fan_in == NULL)
        return M55_GRAPH_ERR_NULL_POINTER;
    if (workspace->module_ids_capacity < port_count ||
        workspace->module_order_capacity < port_count ||
        workspace->indegree_capacity < port_count ||
        workspace->module_emitted_capacity < port_count ||
        workspace->fan_in_capacity < port_count)
        return M55_GRAPH_ERR_WORKSPACE_CAPACITY;

    for (i = 0u; i < port_count; ++i) {
        const m55_graph_port_t *p = &ports[i];
        size_t j;
        if (p->direction > M55_GRAPH_PORT_OUT ||
            p->signal_type > M55_GRAPH_TRIGGER ||
            p->scope > M55_GRAPH_GLOBAL ||
            p->aggregation > M55_GRAPH_AGGREGATION_VOICE_SUM ||
            p->allow_summing > 1u || p->max_fan_in == 0u ||
            (p->max_fan_in > 1u && p->allow_summing == 0u) ||
            (p->aggregation != M55_GRAPH_AGGREGATION_NONE && p->direction != M55_GRAPH_PORT_IN) ||
            (p->aggregation == M55_GRAPH_AGGREGATION_VOICE_SUM && p->scope != M55_GRAPH_GLOBAL))
            return M55_GRAPH_ERR_INVALID_REGISTRY;
        for (j = 0u; j < i; ++j) {
            if (ports[j].port_id == p->port_id) return M55_GRAPH_ERR_INVALID_REGISTRY;
        }
        if (find_module_index(workspace, module_count, p->module_id) == module_count) {
            workspace->module_ids[module_count] = p->module_id;
            ++module_count;
        }
        workspace->fan_in[i] = 0u;
    }

    if (cable_count > 0u && cables == NULL) return M55_GRAPH_ERR_INVALID_CABLE;
    if (cable_count > options->max_cables) return M55_GRAPH_ERR_CAPACITY;
    required_edges = cable_count;
    if (required_edges > 0u && workspace->edges == NULL)
        return M55_GRAPH_ERR_NULL_POINTER;
    if (workspace->edge_capacity < required_edges)
        return M55_GRAPH_ERR_WORKSPACE_CAPACITY;

    /* Capacity counts source-array slots, including disabled records. */
    for (i = 0u; i < cable_count; ++i) {
        const m55_graph_cable_t *c = &cables[i];
        size_t src_index;
        size_t dst_index;
        const m55_graph_port_t *src;
        const m55_graph_port_t *dst;
        size_t j;
        uint16_t next_fan_in;
        uint16_t max_fan_in;

        if (c->signal_type > M55_GRAPH_TRIGGER || c->enabled > 1u)
            return fail_at(plan, M55_GRAPH_ERR_INVALID_CABLE, i);
        if (c->enabled == 0u) continue;

        src_index = find_port_index(ports, port_count, c->src_port_id);
        dst_index = find_port_index(ports, port_count, c->dst_port_id);
        if (src_index == port_count)
            return fail_at(plan, M55_GRAPH_ERR_UNKNOWN_SOURCE, i);
        if (dst_index == port_count)
            return fail_at(plan, M55_GRAPH_ERR_UNKNOWN_DESTINATION, i);
        src = &ports[src_index];
        dst = &ports[dst_index];

        if (src->direction != M55_GRAPH_PORT_OUT || dst->direction != M55_GRAPH_PORT_IN)
            return fail_at(plan, M55_GRAPH_ERR_DIRECTION, i);
        if (src->signal_type != c->signal_type || dst->signal_type != c->signal_type)
            return fail_at(plan, M55_GRAPH_ERR_SIGNAL_TYPE, i);
        if (src->module_id == dst->module_id)
            return fail_at(plan, M55_GRAPH_ERR_SELF_LOOP, i);
        if (src->scope == M55_GRAPH_PER_VOICE && dst->scope == M55_GRAPH_GLOBAL &&
            dst->aggregation != M55_GRAPH_AGGREGATION_VOICE_SUM)
            return fail_at(plan, M55_GRAPH_ERR_SCOPE_MISMATCH, i);

        for (j = 0u; j < edge_count; ++j) {
            if (workspace->edges[j].src_port_id == c->src_port_id &&
                workspace->edges[j].dst_port_id == c->dst_port_id)
                return fail_at(plan, M55_GRAPH_ERR_DUPLICATE_CABLE, i);
        }

        next_fan_in = (uint16_t)(workspace->fan_in[dst_index] + 1u);
        max_fan_in = dst->max_fan_in;
        if ((dst->allow_summing == 0u && next_fan_in > 1u) || next_fan_in > max_fan_in)
            return fail_at(plan, M55_GRAPH_ERR_FANIN_LIMIT, i);
        workspace->fan_in[dst_index] = next_fan_in;

        workspace->edges[edge_count].cable_index = (uint16_t)i;
        workspace->edges[edge_count].src_port_id = c->src_port_id;
        workspace->edges[edge_count].dst_port_id = c->dst_port_id;
        workspace->edges[edge_count].signal_type = c->signal_type;
        ++edge_count;
    }

    for (i = 0u; i < module_count; ++i) {
        workspace->indegree[i] = 0u;
        workspace->module_emitted[i] = 0u;
    }
    for (i = 0u; i < edge_count; ++i) {
        size_t src_index = find_port_index(ports, port_count, workspace->edges[i].src_port_id);
        size_t dst_index = find_port_index(ports, port_count, workspace->edges[i].dst_port_id);
        uint16_t src_module = ports[src_index].module_id;
        uint16_t dst_module = ports[dst_index].module_id;
        size_t dst_module_index = find_module_index(workspace, module_count, dst_module);
        if (!edge_pair_seen_before(workspace->edges, i, src_module, dst_module, ports, port_count)) {
            ++workspace->indegree[dst_module_index];
        }
    }

    /* Kahn's algorithm: min-scan over canonical uint16 module IDs. */
    for (i = 0u; i < module_count; ++i) {
        size_t j;
        size_t selected = module_count;
        for (j = 0u; j < module_count; ++j) {
            if (workspace->module_emitted[j] == 0u && workspace->indegree[j] == 0u &&
                (selected == module_count || workspace->module_ids[j] < workspace->module_ids[selected])) {
                selected = j;
            }
        }
        if (selected == module_count) return M55_GRAPH_ERR_CYCLE;
        workspace->module_emitted[selected] = 1u;
        workspace->module_order[i] = workspace->module_ids[selected];

        {
            size_t e;
            for (e = 0u; e < edge_count; ++e) {
                size_t src_index = find_port_index(ports, port_count, workspace->edges[e].src_port_id);
                size_t dst_index = find_port_index(ports, port_count, workspace->edges[e].dst_port_id);
                uint16_t src_module = ports[src_index].module_id;
                uint16_t dst_module = ports[dst_index].module_id;
                size_t dst_module_index;
                if (src_module != workspace->module_ids[selected] ||
                    edge_pair_seen_before(workspace->edges, e, src_module, dst_module, ports, port_count))
                    continue;
                dst_module_index = find_module_index(workspace, module_count, dst_module);
                if (workspace->indegree[dst_module_index] > 0u) --workspace->indegree[dst_module_index];
            }
        }
    }

    sort_edges(workspace->edges, edge_count, ports, port_count);
    plan->module_count = module_count;
    plan->edge_count = edge_count;
    return M55_GRAPH_OK;
}

const char *m55_graph_error_name(m55_graph_error_t error)
{
    switch (error) {
    case M55_GRAPH_OK: return "OK";
    case M55_GRAPH_ERR_INVALID_OPTIONS: return "ERR_INVALID_OPTIONS";
    case M55_GRAPH_ERR_INVALID_REGISTRY: return "ERR_INVALID_REGISTRY";
    case M55_GRAPH_ERR_UNKNOWN_SOURCE: return "ERR_UNKNOWN_SOURCE";
    case M55_GRAPH_ERR_UNKNOWN_DESTINATION: return "ERR_UNKNOWN_DESTINATION";
    case M55_GRAPH_ERR_DIRECTION: return "ERR_DIRECTION";
    case M55_GRAPH_ERR_SIGNAL_TYPE: return "ERR_SIGNAL_TYPE";
    case M55_GRAPH_ERR_DUPLICATE_CABLE: return "ERR_DUPLICATE_CABLE";
    case M55_GRAPH_ERR_SELF_LOOP: return "ERR_SELF_LOOP";
    case M55_GRAPH_ERR_CYCLE: return "ERR_CYCLE";
    case M55_GRAPH_ERR_CAPACITY: return "ERR_CAPACITY";
    case M55_GRAPH_ERR_FANIN_LIMIT: return "ERR_FANIN_LIMIT";
    case M55_GRAPH_ERR_SCOPE_MISMATCH: return "ERR_SCOPE_MISMATCH";
    case M55_GRAPH_ERR_INVALID_CABLE: return "ERR_INVALID_CABLE";
    case M55_GRAPH_ERR_NULL_POINTER: return "ERR_NULL_POINTER";
    case M55_GRAPH_ERR_WORKSPACE_CAPACITY: return "ERR_WORKSPACE_CAPACITY";
    default: return "ERR_UNKNOWN";
    }
}
