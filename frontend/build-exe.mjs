import fs from 'node:fs';
import path from 'node:path';
import { spawnSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const rootDir = path.resolve(__dirname, '..');
const isWin = process.platform === 'win32';
const npmCmd = isWin ? 'npm.cmd' : 'npm';

function resolveCppBinary() {
  if (process.env.BUDGET_OPTIMIZER_BIN && fs.existsSync(process.env.BUDGET_OPTIMIZER_BIN)) {
    return process.env.BUDGET_OPTIMIZER_BIN;
  }
  const candidates = [
    path.join(rootDir, 'backend', 'cmake-build-release', 'budget_optimizer.exe'),
    path.join(rootDir, 'cmake-build-release', 'backend', 'budget_optimizer.exe'),
    path.join(rootDir, 'backend', 'cmake-build-debug', 'budget_optimizer.exe'),
    path.join(rootDir, 'cmake-build-debug', 'backend', 'budget_optimizer.exe'),
    path.join(rootDir, 'backend', 'build', 'budget_optimizer.exe'),
  ];
  for (const p of candidates) {
    if (fs.existsSync(p)) return p;
  }
  return null;
}

if (!fs.existsSync(path.join(__dirname, 'node_modules'))) {
  const res = spawnSync(npmCmd, ['install'], { cwd: __dirname, stdio: 'inherit', shell: isWin });
  if (res.status !== 0) process.exit(res.status || 1);
}

const cppBin = resolveCppBinary();
if (!cppBin) {
  console.error('[Build_Standalone_EXE] Error: budget_optimizer.exe not found. Build C++ backend first.');
  process.exit(1);
}

// Stage the active C++ binary and sibling libwinpthread-1.dll for electron-builder
const stagedDir = path.join(__dirname, '.staged-bin');
fs.mkdirSync(stagedDir, { recursive: true });
const targetBinName = path.basename(cppBin);
fs.copyFileSync(cppBin, path.join(stagedDir, targetBinName));

const siblingDll = path.join(path.dirname(cppBin), 'libwinpthread-1.dll');
if (fs.existsSync(siblingDll)) {
  fs.copyFileSync(siblingDll, path.join(stagedDir, 'libwinpthread-1.dll'));
}

console.log(`[Build_Standalone_EXE] Staged C++ binary: ${cppBin}`);

const tscCli = path.join(__dirname, 'node_modules', 'typescript', 'bin', 'tsc');
const viteCli = path.join(__dirname, 'node_modules', 'vite', 'bin', 'vite.js');

const tscRes = spawnSync(process.execPath, [tscCli], { cwd: __dirname, stdio: 'inherit' });
if (tscRes.status !== 0) process.exit(tscRes.status || 1);

const viteRes = spawnSync(process.execPath, [viteCli, 'build'], { cwd: __dirname, stdio: 'inherit' });
if (viteRes.status !== 0) process.exit(viteRes.status || 1);

const builderCli = path.join(__dirname, 'node_modules', 'electron-builder', 'cli.js');
const packRes = spawnSync(process.execPath, [builderCli, '--win', 'portable'], {
  cwd: __dirname,
  stdio: 'inherit',
});
process.exit(packRes.status ?? 0);
