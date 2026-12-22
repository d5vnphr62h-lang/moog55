#include "m55_graph.h"
#include "patchgraph_fixture.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition, message) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL: %s (line %d)\n", (message), __LINE__); \
        return 1; \
    } \
} while (0)

static void init_workspace(
    m55_graph_workspace_t *ws,
    uint16_t *module_ids,
    uint16_t *module_order,
    uint16_t *indegree,
    uint8_t *emitted,
    uint16_t *fan_in,
    m55_graph_edge_t *edges)
{
    ws->module_ids = module_ids;
    ws->module_ids_capacity = 32u;
    ws->module_order = module_order;
    ws->module_order_capacity = 32u;
    ws->indegree = indegree;
    ws->indegree_capacity = 32u;
    ws->module_emitted = emitted;
    ws->module_emitted_capacity = 32u;
    ws->fan_in = fan_in;
    ws->fan_in_capacity = 32u;
    ws->edges = edges;
    ws->edge_capacity = M55_MAX_CABLES;
}

static int check_edge_indices(
    const m55_graph_plan_t *plan,
    const m55_graph_workspace_t *ws,
    const m55_graph_cable_t *cables,
    size_t cable_count)
{
    size_t i;
    for (i = 0u; i < plan->edge_count; ++i) {
        const m55_graph_edge_t *edge = &ws->edges[i];
        const m55_graph_cable_t *source;
        if ((size_t)edge->cable_index >= cable_count) return 0;
        source = &cables[edge->cable_index];
        if (source->enabled == 0u || source->src_port_id != edge->src_port_id ||
            source->dst_port_id != edge->dst_port_id || source->signal_type != edge->signal_type)
            return 0;
    }
    return 1;
}

static int run_fixture_case(const fixture_case_t *test_case)
{
    uint16_t module_ids[32], module_order[32], indegree[32], fan_in[32];
    uint8_t emitted[32];
    m55_graph_edge_t edges[M55_MAX_CABLES];
    m55_graph_workspace_t ws;
    m55_graph_options_t options;
    m55_graph_plan_t plan;
    m55_graph_error_t error;
    size_t i;

    init_workspace(&ws, module_ids, module_order, indegree, emitted, fan_in, edges);
    options.max_cables = test_case->max_cables;
    error = m55_graph_validate_and_plan(
        fixture_ports, sizeof(fixture_ports) / sizeof(fixture_ports[0]),
        test_case->cables, test_case->cable_count, &options, &ws, &plan);
    if (error != test_case->expected_error) {
        fprintf(stderr, "FAIL: %s expected %s got %s\n", test_case->name,
            m55_graph_error_name(test_case->expected_error), m55_graph_error_name(error));
        return 1;
    }
    if (error != M55_GRAPH_OK) return 0;
    if (!check_edge_indices(&plan, &ws, test_case->cables, test_case->cable_count)) {
        fprintf(stderr, "FAIL: %s cableIndex does not resolve to original cable\n", test_case->name);
        return 1;
    }
    if (test_case->expected_edge_indices != NULL) {
        if (plan.edge_count != test_case->expected_edge_count) return 1;
        for (i = 0u; i < plan.edge_count; ++i) {
            if (ws.edges[i].cable_index != test_case->expected_edge_indices[i]) {
                fprintf(stderr, "FAIL: %s expected cableIndex %u at edge %lu, got %u\n",
                    test_case->name, (unsigned)test_case->expected_edge_indices[i],
                    (unsigned long)i, (unsigned)ws.edges[i].cable_index);
                return 1;
            }
        }
    }
    return 0;
}

static int test_permutation(const fixture_case_t *test_case)
{
    uint16_t ids_a[32], order_a[32], indegree_a[32], fan_a[32];
    uint8_t emitted_a[32];
    m55_graph_edge_t edges_a[M55_MAX_CABLES];
    uint16_t ids_b[32], order_b[32], indegree_b[32], fan_b[32];
    uint8_t emitted_b[32];
    m55_graph_edge_t edges_b[M55_MAX_CABLES];
    m55_graph_workspace_t ws_a, ws_b;
    m55_graph_options_t options;
    m55_graph_plan_t plan_a, plan_b;
    m55_graph_error_t err_a, err_b;
    size_t i;

    if (test_case->permuted_cables == NULL) return 0;
    init_workspace(&ws_a, ids_a, order_a, indegree_a, emitted_a, fan_a, edges_a);
    init_workspace(&ws_b, ids_b, order_b, indegree_b, emitted_b, fan_b, edges_b);
    options.max_cables = test_case->max_cables;
    err_a = m55_graph_validate_and_plan(fixture_ports,
        sizeof(fixture_ports) / sizeof(fixture_ports[0]), test_case->cables,
        test_case->cable_count, &options, &ws_a, &plan_a);
    err_b = m55_graph_validate_and_plan(fixture_ports,
        sizeof(fixture_ports) / sizeof(fixture_ports[0]), test_case->permuted_cables,
        test_case->permuted_cable_count, &options, &ws_b, &plan_b);
    CHECK(err_a == err_b, "permutation error code");
    CHECK(err_a == M55_GRAPH_OK, "permutation fixtures must validate");
    CHECK(plan_a.module_count == plan_b.module_count, "permutation module count");
    CHECK(plan_a.edge_count == plan_b.edge_count, "permutation edge count");
    for (i = 0u; i < plan_a.module_count; ++i)
        CHECK(order_a[i] == order_b[i], "permutation moduleOrder");
    for (i = 0u; i < plan_a.edge_count; ++i) {
        CHECK(edges_a[i].src_port_id == edges_b[i].src_port_id, "permutation srcPortId");
        CHECK(edges_a[i].dst_port_id == edges_b[i].dst_port_id, "permutation dstPortId");
        CHECK(edges_a[i].signal_type == edges_b[i].signal_type, "permutation signalType");
    }
    CHECK(check_edge_indices(&plan_a, &ws_a, test_case->cables, test_case->cable_count),
        "first permutation cableIndex resolution");
    CHECK(check_edge_indices(&plan_b, &ws_b, test_case->permuted_cables, test_case->permuted_cable_count),
        "second permutation cableIndex resolution");
    return 0;
}

int main(void)
{
    size_t i;
    size_t passed = 0u;
    uint16_t ids[32], order[32], indegree[32], fan[32];
    uint8_t emitted[32];
    m55_graph_edge_t edges[M55_MAX_CABLES];
    m55_graph_workspace_t ws;
    m55_graph_plan_t plan;
    m55_graph_options_t options = { 0u };
    const m55_graph_cable_t dummy_cable = { 1u, 2u, M55_GRAPH_AUDIO, 1u };

    for (i = 0u; i < FIXTURE_CASE_COUNT; ++i) {
        CHECK(run_fixture_case(&fixture_cases[i]) == 0, "shared JSON fixture case");
        ++passed;
    }

    {
        const fixture_case_t *permutation = NULL;
        for (i = 0u; i < FIXTURE_CASE_COUNT; ++i) {
            if (fixture_cases[i].permuted_cables != NULL) permutation = &fixture_cases[i];
        }
        CHECK(permutation != NULL, "permutation fixture exists");
        CHECK(test_permutation(permutation) == 0, "permutation parity");
        ++passed;
    }

    init_workspace(&ws, ids, order, indegree, emitted, fan, edges);
    CHECK(m55_graph_validate_and_plan(fixture_ports,
        sizeof(fixture_ports) / sizeof(fixture_ports[0]), NULL, 0u,
        NULL, &ws, &plan) == M55_GRAPH_ERR_INVALID_OPTIONS, "NULL options rejected");

    options.max_cables = (uint16_t)(M55_MAX_CABLES + 1u);
    CHECK(m55_graph_validate_and_plan(fixture_ports,
        sizeof(fixture_ports) / sizeof(fixture_ports[0]), NULL, 0u,
        &options, &ws, &plan) == M55_GRAPH_ERR_INVALID_OPTIONS, "over-budget option rejected");

    options.max_cables = 0u;
    CHECK(m55_graph_validate_and_plan(fixture_ports,
        sizeof(fixture_ports) / sizeof(fixture_ports[0]), &dummy_cable, 1u,
        &options, &ws, &plan) == M55_GRAPH_ERR_CAPACITY, "capacity boundary");

    {
        m55_graph_port_t duplicate_ports[2] = { fixture_ports[0], fixture_ports[0] };
        m55_graph_port_t invalid_fan_in[2] = { fixture_ports[0], fixture_ports[1] };
        m55_graph_port_t invalid_voice_sum = fixture_ports[8];
        invalid_fan_in[1].max_fan_in = 2u;
        invalid_fan_in[1].allow_summing = 0u;
        invalid_voice_sum.scope = M55_GRAPH_PER_VOICE;
        CHECK(m55_graph_validate_and_plan(duplicate_ports, 2u, NULL, 0u,
            &options, &ws, &plan) == M55_GRAPH_ERR_INVALID_REGISTRY, "duplicate registry IDs");
        CHECK(m55_graph_validate_and_plan(invalid_fan_in, 2u, NULL, 0u,
            &options, &ws, &plan) == M55_GRAPH_ERR_INVALID_REGISTRY, "invalid fan-in registry");
        CHECK(m55_graph_validate_and_plan(&invalid_voice_sum, 1u, NULL, 0u,
            &options, &ws, &plan) == M55_GRAPH_ERR_INVALID_REGISTRY, "VOICE_SUM must be GLOBAL");
    }

    puts("C11 patchgraph v1.1: shared fixtures and defensive API checks passed");
    printf("C11 graph cases: %lu\n", (unsigned long)passed);
    return 0;
}
