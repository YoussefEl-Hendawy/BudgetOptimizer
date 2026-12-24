import fs from 'node:fs';
import path from 'node:path';
import { spawn, spawnSync } from 'node:child_process';
import { createRequire } from 'node:module';
import { fileURLToPath } from 'node:url';

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const isWin = process.platform === 'win32';
const npmCmd = isWin ? 'npm.cmd' : 'npm';

function newestMtimeMs(dir) {
  let latest = 0;
  for (const entry of fs.readdirSync(dir, { withFileTypes: true })) {
    const full = path.join(dir, entry.name);
    if (entry.isDirectory()) {
      latest = Math.max(latest, newestMtimeMs(full));
    } else {
      latest = Math.max(latest, fs.statSync(full).mtimeMs);
    }
  }
  return latest;
}

if (!fs.existsSync(path.join(__dirname, 'node_modules'))) {
  console.log('[BudgetOptimizer_UI] Installing frontend npm dependencies...');
  const installRes = spawnSync(npmCmd, ['install'], {
    cwd: __dirname,
    stdio: 'inherit',
    shell: isWin,
  });
  if (installRes.status !== 0) {
    process.exit(installRes.status || 1);
  }
}

const distIndex = path.join(__dirname, 'dist', 'index.html');
const srcDir = path.join(__dirname, 'src');
const needsBuild =
  !fs.existsSync(distIndex) ||
  (fs.existsSync(srcDir) && newestMtimeMs(srcDir) > fs.statSync(distIndex).mtimeMs);

if (needsBuild) {
  console.log('[BudgetOptimizer_UI] Building React UI bundle...');
  const tscCli = path.join(__dirname, 'node_modules', 'typescript', 'bin', 'tsc');
  const viteCli = path.join(__dirname, 'node_modules', 'vite', 'bin', 'vite.js');
  const tscRes = spawnSync(process.execPath, [tscCli], { cwd: __dirname, stdio: 'inherit' });
  if (tscRes.status !== 0) process.exit(tscRes.status || 1);
  const viteRes = spawnSync(process.execPath, [viteCli, 'build'], { cwd: __dirname, stdio: 'inherit' });
  if (viteRes.status !== 0) process.exit(viteRes.status || 1);
}

const require = createRequire(import.meta.url);
const electronBin = require('electron');

if (process.env.BUDGET_OPTIMIZER_BIN) {
  console.log(`[BudgetOptimizer_UI] Using C++ binary: ${process.env.BUDGET_OPTIMIZER_BIN}`);
}

const child = spawn(electronBin, ['.'], {
  cwd: __dirname,
  stdio: 'inherit',
  env: process.env,
});

child.on('close', (code) => {
  process.exit(code ?? 0);
});
