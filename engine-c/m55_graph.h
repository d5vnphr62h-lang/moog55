#ifndef M55_GRAPH_H
#define M55_GRAPH_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define M55_MAX_CABLES 12

typedef enum {
    M55_GRAPH_AUDIO = 0,
    M55_GRAPH_CV = 1,
    M55_GRAPH_GATE = 2,
    M55_GRAPH_TRIGGER = 3
} m55_graph_signal_t;

typedef enum {
    M55_GRAPH_PER_VOICE = 0,
    M55_GRAPH_GLOBAL = 1
} m55_graph_scope_t;

typedef enum {
    M55_GRAPH_AGGREGATION_NONE = 0,
    M55_GRAPH_AGGREGATION_VOICE_SUM = 1
} m55_graph_aggregation_t;

typedef enum {
    M55_GRAPH_PORT_IN = 0,
    M55_GRAPH_PORT_OUT = 1
} m55_graph_direction_t;

typedef enum {
    M55_GRAPH_OK = 0,
    M55_GRAPH_ERR_INVALID_OPTIONS,
    M55_GRAPH_ERR_INVALID_REGISTRY,
    M55_GRAPH_ERR_UNKNOWN_SOURCE,
    M55_GRAPH_ERR_UNKNOWN_DESTINATION,
    M55_GRAPH_ERR_DIRECTION,
    M55_GRAPH_ERR_SIGNAL_TYPE,
    M55_GRAPH_ERR_DUPLICATE_CABLE,
    M55_GRAPH_ERR_SELF_LOOP,
    M55_GRAPH_ERR_CYCLE,
    M55_GRAPH_ERR_CAPACITY,
    M55_GRAPH_ERR_FANIN_LIMIT,
    M55_GRAPH_ERR_SCOPE_MISMATCH,
    M55_GRAPH_ERR_INVALID_CABLE,
    M55_GRAPH_ERR_NULL_POINTER,
    M55_GRAPH_ERR_WORKSPACE_CAPACITY
} m55_graph_error_t;

typedef struct {
    uint16_t port_id;
    uint16_t module_id;
    uint8_t direction;
    uint8_t signal_type;
    uint8_t scope;
    uint8_t aggregation;
    uint8_t allow_summing;
    uint8_t max_fan_in; /* Canonical registry value; 1 when unspecified. */
} m55_graph_port_t;

typedef struct {
    uint16_t src_port_id;
    uint16_t dst_port_id;
    uint8_t signal_type;
    uint8_t enabled; /* 1 = enabled; 0 = disabled. */
} m55_graph_cable_t;

typedef struct {
    uint16_t cable_index; /* Original zero-based index in the source patch array. */
    uint16_t src_port_id;
    uint16_t dst_port_id;
    uint8_t signal_type;
} m55_graph_edge_t;

typedef struct {
    uint16_t max_cables; /* Required; 0..M55_MAX_CABLES. */
} m55_graph_options_t;

typedef struct {
    uint16_t *module_ids;
    size_t module_ids_capacity;
    uint16_t *module_order;
    size_t module_order_capacity;
    uint16_t *indegree;
    size_t indegree_capacity;
    uint8_t *module_emitted;
    size_t module_emitted_capacity;
    uint16_t *fan_in;
    size_t fan_in_capacity;
    m55_graph_edge_t *edges;
    size_t edge_capacity;
} m55_graph_workspace_t;

typedef struct {
    size_t module_count;
    size_t edge_count;
    uint16_t error_cable_index;
} m55_graph_plan_t;

/*
 * Strict, allocation-free graph validation/planning.
 * All workspace storage is supplied by the caller. The function is intended
 * for patch/control-thread use, never the audio callback.
 */
m55_graph_error_t m55_graph_validate_and_plan(
    const m55_graph_port_t *ports,
    size_t port_count,
    const m55_graph_cable_t *cables,
    size_t cable_count,
    const m55_graph_options_t *options,
    m55_graph_workspace_t *workspace,
    m55_graph_plan_t *plan);

const char *m55_graph_error_name(m55_graph_error_t error);

#ifdef __cplusplus
}
#endif

#endif
