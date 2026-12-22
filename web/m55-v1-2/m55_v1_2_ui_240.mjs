// Standalone 240x240 canvas renderer for the isolated v1.2 simulator.
// It never replaces or imports the existing webplayer LCD/DSP code.
import { M55_V1_2_REGISTRY } from "./m55_v1_2_schema.mjs";

const COLORS = Object.freeze({
  bg: "#101214", panel: "#202326", border: "#596067", text: "#f0f1f2",
  muted: "#aeb4ba", cable: "#f4f4f4", normal: "#b7bec5", switched: "#d0a56b",
});

const routeStyle = {
  PATCH_CABLE: { color: COLORS.cable, dash: [] },
  NORMAL_ROUTE: { color: COLORS.normal, dash: [2, 3] },
  SWITCH_ROUTE: { color: COLORS.switched, dash: [7, 4] },
};

export function renderM55Home(canvas, patch, { page = 0, pageSize = 5 } = {}) {
  const ctx = setup(canvas);
  const modules = [...patch.modules].sort((a, b) =>
    (M55_V1_2_REGISTRY[a.type]?.tier ?? 9) - (M55_V1_2_REGISTRY[b.type]?.tier ?? 9));
  const pages = Math.max(1, Math.ceil(modules.length / pageSize));
  const currentPage = Math.max(0, Math.min(page, pages - 1));
  const visible = modules.slice(currentPage * pageSize, (currentPage + 1) * pageSize);
  const positions = new Map();
  visible.forEach((m, i) => positions.set(m.id, { x: 16 + (i % 2) * 112, y: 34 + Math.floor(i / 2) * 62 }));
  drawRoutes(ctx, patch, positions, true);
  visible.forEach(m => drawModule(ctx, m, positions.get(m.id), 98, 30));
  footer(ctx, patch.name, `HOME  ${currentPage + 1}/${pages}  ${patch.modules.length} MOD`);
  return { page: currentPage, pages, visibleModuleIds: visible.map(m => m.id) };
}

export function renderM55Patch(canvas, patch, { selectedRoute = 0, page = 0, pageSize = 4 } = {}) {
  const ctx = setup(canvas);
  const start = page * pageSize;
  const routes = patch.routes.slice(start, start + pageSize);
  ctx.font = "bold 10px sans-serif";
  ctx.fillStyle = COLORS.text;
  ctx.fillText("PATCH ROUTING", 9, 17);
  routes.forEach((r, i) => {
    const y = 31 + i * 46;
    const style = routeStyle[r.routeClass] ?? routeStyle.PATCH_CABLE;
    ctx.strokeStyle = style.color; ctx.setLineDash(style.dash); ctx.lineWidth = i + start === selectedRoute ? 3 : 1.5;
    ctx.beginPath(); ctx.moveTo(9, y + 7); ctx.lineTo(27, y + 7); ctx.stroke(); ctx.setLineDash([]);
    ctx.fillStyle = i + start === selectedRoute ? "#ffffff" : COLORS.muted;
    ctx.font = "9px monospace";
    ctx.fillText(`${r.srcMod}.${r.srcPort}`, 34, y + 5);
    ctx.fillText(`→ ${r.dstMod}.${r.dstPort}`, 34, y + 18);
    ctx.fillStyle = COLORS.muted;
    ctx.fillText(`${r.routeClass}  ${r.coupling ?? ""}`, 34, y + 31);
  });
  footer(ctx, patch.name, `PATCH  ${Math.min(start + 1, patch.routes.length)}-${Math.min(start + routes.length, patch.routes.length)} / ${patch.routes.length}`);
  return { page, visibleRouteIds: routes.map(r => r.id) };
}

function setup(canvas) {
  if (!canvas || typeof canvas.getContext !== "function") throw new TypeError("A canvas element is required");
  canvas.width = 240; canvas.height = 240;
  const ctx = canvas.getContext("2d");
  ctx.fillStyle = COLORS.bg; ctx.fillRect(0, 0, 240, 240);
  ctx.strokeStyle = COLORS.border; ctx.strokeRect(0.5, 0.5, 239, 239);
  return ctx;
}
function drawRoutes(ctx, patch, positions, overview) {
  for (const r of patch.routes) {
    const a = positions.get(r.srcMod), b = positions.get(r.dstMod);
    if (!a || !b) continue;
    const style = routeStyle[r.routeClass] ?? routeStyle.PATCH_CABLE;
    ctx.strokeStyle = style.color; ctx.lineWidth = 1.2; ctx.setLineDash(style.dash);
    ctx.beginPath(); ctx.moveTo(a.x + 48, a.y + 30); ctx.lineTo(b.x + 48, b.y + 30); ctx.stroke();
    ctx.setLineDash([]);
  }
}
function drawModule(ctx, module, p, w, h) {
  const def = M55_V1_2_REGISTRY[module.type];
  ctx.fillStyle = COLORS.panel; ctx.fillRect(p.x, p.y, w, h);
  ctx.strokeStyle = COLORS.border; ctx.strokeRect(p.x, p.y, w, h);
  ctx.fillStyle = COLORS.text; ctx.font = "bold 9px sans-serif";
  ctx.fillText(module.type, p.x + 5, p.y + 12);
  ctx.fillStyle = COLORS.muted; ctx.font = "8px sans-serif";
  ctx.fillText(`T${def?.tier ?? "?"} · ${def?.capability ?? "unknown"}`, p.x + 5, p.y + 24);
}
function footer(ctx, name, status) {
  ctx.fillStyle = COLORS.bg; ctx.fillRect(0, 211, 240, 29);
  ctx.fillStyle = COLORS.text; ctx.font = "bold 9px sans-serif";
  ctx.fillText(String(name).slice(0, 29), 8, 223);
  ctx.fillStyle = COLORS.muted; ctx.font = "8px monospace";
  ctx.fillText(status, 8, 235);
}
