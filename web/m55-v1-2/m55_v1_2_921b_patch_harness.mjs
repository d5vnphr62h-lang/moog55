#!/usr/bin/env node
// Apply a supplied unified diff only to a temporary copy of the schema, then run
// the candidate contract tests. The working tree and repository files are untouched.
import { mkdtemp, mkdir, readFile, writeFile, rm, copyFile } from "node:fs/promises";
import { tmpdir } from "node:os";
import { join, dirname, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { spawnSync } from "node:child_process";

const here = dirname(fileURLToPath(import.meta.url));
const repoRoot = resolve(here, "../..");
const patchPath = process.argv[2];
if (!patchPath) {
  console.error("Usage: node web/m55-v1-2/m55_v1_2_921b_patch_harness.mjs /path/to/921b.patch");
  process.exit(2);
}
const temp = await mkdtemp(join(tmpdir(), "m55-921b-patch-"));
const rel = "web/m55-v1-2/m55_v1_2_schema.mjs";
const target = join(temp, rel);
try {
  await mkdir(dirname(target), { recursive: true });
  await copyFile(join(repoRoot, rel), target);
  const applied = spawnSync("git", ["apply", "--directory", temp, resolve(patchPath)], {
    cwd: repoRoot, encoding: "utf8",
  });
  if (applied.status !== 0) {
    console.error(applied.stderr || applied.stdout || "git apply failed");
    process.exitCode = 1;
  } else {
    const run = spawnSync(process.execPath, ["--test", join(here, "m55_v1_2_921b_candidate.test.mjs")], {
      cwd: repoRoot,
      encoding: "utf8",
      env: { ...process.env, M55_SCHEMA_PATH: target },
    });
    process.stdout.write(run.stdout);
    process.stderr.write(run.stderr);
    process.exitCode = run.status ?? 1;
  }
} finally {
  await rm(temp, { recursive: true, force: true });
}
