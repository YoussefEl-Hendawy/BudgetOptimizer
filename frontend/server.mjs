import http from 'node:http';
import fs from 'node:fs';
import path from 'node:path';
import { spawn } from 'node:child_process';
import { fileURLToPath } from 'node:url';

const __filename = fileURLToPath(import.meta.url);
const __dirname = path.dirname(__filename);
const ROOT_DIR = path.resolve(__dirname, '..');
const PORT = Number(process.env.BRIDGE_PORT || 3001);

function findCppBinary() {
  const candidates = [
    path.join(ROOT_DIR, 'backend', 'cmake-build-release', 'budget_optimizer.exe'),
    path.join(ROOT_DIR, 'backend', 'cmake-build-debug', 'budget_optimizer.exe'),
    path.join(ROOT_DIR, 'backend', 'build', 'budget_optimizer.exe'),
    path.join(ROOT_DIR, 'backend', 'cmake-build-release', 'budget_optimizer'),
    path.join(ROOT_DIR, 'backend', 'cmake-build-debug', 'budget_optimizer'),
    path.join(ROOT_DIR, 'backend', 'build', 'budget_optimizer'),
  ];
  for (const p of candidates) {
    if (fs.existsSync(p)) {
      return p;
    }
  }
  return null;
}

function runCppOptimizer(payloadJson) {
  return new Promise((resolve, reject) => {
    const binPath = findCppBinary();
    if (!binPath) {
      reject(
        new Error(
          'Compiled C++ backend executable (budget_optimizer) not found. Build backend/ with CMake first.'
        )
      );
      return;
    }

    const child = spawn(binPath, ['--mode', 'json-stdin'], {
      cwd: path.dirname(binPath),
      stdio: ['pipe', 'pipe', 'pipe'],
    });

    let stdout = '';
    let stderr = '';

    child.stdout.on('data', (chunk) => {
      stdout += chunk.toString('utf8');
    });
    child.stderr.on('data', (chunk) => {
      stderr += chunk.toString('utf8');
    });
    child.on('error', (err) => {
      reject(err);
    });
    child.on('close', (code) => {
      if (code !== 0) {
        reject(new Error(stderr || `C++ engine exited with code ${code}`));
        return;
      }
      try {
        const parsed = JSON.parse(stdout);
        resolve({ parsed, binaryPath: binPath });
      } catch (parseErr) {
        reject(new Error(`Invalid JSON returned from C++ backend: ${parseErr.message}`));
      }
    });

    child.stdin.write(payloadJson, 'utf8');
    child.stdin.end();
  });
}

function sendJson(res, status, data) {
  const body = JSON.stringify(data);
  res.writeHead(status, {
    'Content-Type': 'application/json; charset=utf-8',
    'Access-Control-Allow-Origin': '*',
    'Access-Control-Allow-Methods': 'GET, POST, OPTIONS',
    'Access-Control-Allow-Headers': 'Content-Type',
  });
  res.end(body);
}

const MIME_TYPES = {
  '.html': 'text/html; charset=utf-8',
  '.js': 'application/javascript; charset=utf-8',
  '.css': 'text/css; charset=utf-8',
  '.svg': 'image/svg+xml',
  '.json': 'application/json; charset=utf-8',
};

const DIST_DIR = path.join(__dirname, 'dist');

const server = http.createServer(async (req, res) => {
  const urlPath = (req.url || '/').split('?')[0];

  if (req.method === 'OPTIONS') {
    res.writeHead(204, {
      'Access-Control-Allow-Origin': '*',
      'Access-Control-Allow-Methods': 'GET, POST, OPTIONS',
      'Access-Control-Allow-Headers': 'Content-Type',
    });
    res.end();
    return;
  }

  if (req.method === 'GET' && urlPath === '/api/health') {
    const binPath = findCppBinary();
    sendJson(res, 200, {
      ok: Boolean(binPath),
      binaryPath: binPath,
      engine: 'CSE 221 C++17 Native Optimizer',
    });
    return;
  }

  if (req.method === 'POST' && urlPath === '/api/optimize') {
    let rawBody = '';
    req.on('data', (chunk) => {
      rawBody += chunk.toString('utf8');
      if (rawBody.length > 5_000_000) {
        req.destroy();
      }
    });
    req.on('end', async () => {
      try {
        const startedAt = performance.now();
        const { parsed, binaryPath } = await runCppOptimizer(rawBody);
        const bridgeRoundTripMs = Number((performance.now() - startedAt).toFixed(2));
        sendJson(res, 200, {
          ...parsed,
          _bridgeMeta: {
            binaryPath,
            bridgeRoundTripMs,
          },
        });
      } catch (err) {
        sendJson(res, 500, { error: err.message });
      }
    });
    return;
  }

  // Optional static serving from dist/ if built
  if (fs.existsSync(DIST_DIR)) {
    let filePath = path.join(DIST_DIR, urlPath === '/' ? 'index.html' : urlPath);
    if (!fs.existsSync(filePath) || fs.statSync(filePath).isDirectory()) {
      filePath = path.join(DIST_DIR, 'index.html');
    }
    const ext = path.extname(filePath);
    res.writeHead(200, { 'Content-Type': MIME_TYPES[ext] || 'application/octet-stream' });
    fs.createReadStream(filePath).pipe(res);
    return;
  }

  sendJson(res, 404, { error: 'Not found' });
});

server.listen(PORT, '127.0.0.1', () => {
  const binPath = findCppBinary();
  console.log(`[C++ Bridge] Listening on http://127.0.0.1:${PORT}`);
  console.log(`[C++ Bridge] Binary: ${binPath || 'NOT FOUND - build backend/ first!'}`);
});
