import { spawn } from 'node:child_process';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const isWin = process.platform === 'win32';

const bridge = spawn('node', ['server.mjs'], {
  cwd: __dirname,
  stdio: 'inherit',
});

const vite = spawn(isWin ? 'npm.cmd' : 'npm', ['run', 'dev'], {
  cwd: __dirname,
  stdio: 'inherit',
  shell: isWin,
});

function shutdown() {
  bridge.kill();
  vite.kill();
  process.exit(0);
}

process.on('SIGINT', shutdown);
process.on('SIGTERM', shutdown);
