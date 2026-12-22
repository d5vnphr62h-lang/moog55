'use strict';
const fs = require('fs');
const path = require('path');
const input = process.argv[2] || path.join(__dirname, 'fixtures/patchgraph_v1_1.json');
const output = process.argv[3] || path.join(__dirname, 'build/patchgraph_fixture.h');
const data = JSON.parse(fs.readFileSync(input, 'utf8'));
const errors = {
  ERR_INVALID_OPTIONS: 'M55_GRAPH_ERR_INVALID_OPTIONS',
  ERR_INVALID_REGISTRY: 'M55_GRAPH_ERR_INVALID_REGISTRY',
  ERR_UNKNOWN_SOURCE: 'M55_GRAPH_ERR_UNKNOWN_SOURCE',
  ERR_UNKNOWN_DESTINATION: 'M55_GRAPH_ERR_UNKNOWN_DESTINATION',
  ERR_DIRECTION: 'M55_GRAPH_ERR_DIRECTION',
  ERR_SIGNAL_TYPE: 'M55_GRAPH_ERR_SIGNAL_TYPE',
  ERR_DUPLICATE_CABLE: 'M55_GRAPH_ERR_DUPLICATE_CABLE',
  ERR_SELF_LOOP: 'M55_GRAPH_ERR_SELF_LOOP',
  ERR_CYCLE: 'M55_GRAPH_ERR_CYCLE',
  ERR_CAPACITY: 'M55_GRAPH_ERR_CAPACITY',
  ERR_FANIN_LIMIT: 'M55_GRAPH_ERR_FANIN_LIMIT',
  ERR_SCOPE_MISMATCH: 'M55_GRAPH_ERR_SCOPE_MISMATCH',
  ERR_INVALID_CABLE: 'M55_GRAPH_ERR_INVALID_CABLE'
};
const direction = { in: 'M55_GRAPH_PORT_IN', out: 'M55_GRAPH_PORT_OUT' };
const aggregation = { VOICE_SUM: 'M55_GRAPH_AGGREGATION_VOICE_SUM' };
const q = s => JSON.stringify(s);
const ports = data.registry.map(p =>
  '    { ' + [p.id, p.moduleId, direction[p.direction], p.signalType,
    p.scope === 0 ? 'M55_GRAPH_PER_VOICE' : 'M55_GRAPH_GLOBAL',
    p.aggregation ? aggregation[p.aggregation] : 'M55_GRAPH_AGGREGATION_NONE',
    p.allowSumming ? 1 : 0, p.maxFanIn === undefined ? 1 : p.maxFanIn].join(', ') + ' }'
).join(',\n');

const declarations = [];
const rows = [];
function emitCables(name, cables) {
  const values = cables.length ? cables : [{src:0,dst:0,signalType:0,enabled:false}];
  declarations.push('static const m55_graph_cable_t ' + name + '[] = {\n' +
    values.map(c => '    { ' + [c.src,c.dst,c.signalType,c.enabled === false ? 0 : 1].join(', ') + ' }').join(',\n') +
    '\n};');
}
data.cases.forEach((c, i) => {
  const name = 'fixture_case_' + i;
  emitCables(name + '_cables', c.cables);
  let permutedName = 'NULL';
  if (c.permutedCables) {
    emitCables(name + '_permuted', c.permutedCables);
    permutedName = name + '_permuted';
  }
  let indicesName = 'NULL';
  if (c.expect.edgeIndices) {
    indicesName = name + '_edge_indices';
    declarations.push('static const uint16_t ' + indicesName + '[] = { ' + c.expect.edgeIndices.join(', ') + ' };');
  }
  rows.push('    { ' + [
    q(c.name), name + '_cables', c.cables.length, c.options.maxCables,
    c.expect.ok ? 'M55_GRAPH_OK' : errors[c.expect.error],
    indicesName, c.expect.edgeIndices ? c.expect.edgeIndices.length : 0,
    permutedName, c.permutedCables ? c.permutedCables.length : 0
  ].join(', ') + ' }');
});

const header = `/* Generated from tests/fixtures/patchgraph_v1_1.json. Do not edit by hand. */
#ifndef M55_PATCHGRAPH_FIXTURE_H
#define M55_PATCHGRAPH_FIXTURE_H
#include "m55_graph.h"

static const m55_graph_port_t fixture_ports[] = {
${ports}
};

typedef struct {
    const char *name;
    const m55_graph_cable_t *cables;
    size_t cable_count;
    uint16_t max_cables;
    m55_graph_error_t expected_error;
    const uint16_t *expected_edge_indices;
    size_t expected_edge_count;
    const m55_graph_cable_t *permuted_cables;
    size_t permuted_cable_count;
} fixture_case_t;

${declarations.join('\n\n')}

static const fixture_case_t fixture_cases[] = {
${rows.join(',\n')}
};
#define FIXTURE_CASE_COUNT (sizeof(fixture_cases) / sizeof(fixture_cases[0]))
#endif
`;
fs.mkdirSync(path.dirname(output), { recursive: true });
fs.writeFileSync(output, header);
console.log('generated ' + output + ' from ' + data.cases.length + ' shared cases');
