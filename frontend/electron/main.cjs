const { app, BrowserWindow, ipcMain, nativeTheme } = require('electron');
const path = require('node:path');
const fs = require('node:fs');
const { spawn } = require('node:child_process');

// Ensure dark native title bar and controls on Windows
nativeTheme.themeSource = 'dark';

function findCppBinary() {
  if (!app.isPackaged && process.env.BUDGET_OPTIMIZER_BIN && fs.existsSync(process.env.BUDGET_OPTIMIZER_BIN)) {
    return process.env.BUDGET_OPTIMIZER_BIN;
  }

  const candidates = app.isPackaged
    ? [
        path.join(process.resourcesPath, 'bin', 'budget_optimizer.exe'),
        path.join(process.resourcesPath, 'bin', 'budget_optimizer'),
      ]
    : [
        path.resolve(__dirname, '..', '..', 'cmake-build-release', 'backend', 'budget_optimizer.exe'),
        path.resolve(__dirname, '..', '..', 'cmake-build-debug', 'backend', 'budget_optimizer.exe'),
        path.resolve(__dirname, '..', '..', 'backend', 'cmake-build-release', 'budget_optimizer.exe'),
        path.resolve(__dirname, '..', '..', 'backend', 'cmake-build-debug', 'budget_optimizer.exe'),
        path.resolve(__dirname, '..', '..', 'backend', 'build', 'budget_optimizer.exe'),
        path.resolve(__dirname, '..', '..', 'cmake-build-release', 'backend', 'budget_optimizer'),
        path.resolve(__dirname, '..', '..', 'backend', 'cmake-build-release', 'budget_optimizer'),
      ];

  let bestPath = null;
  let bestMtime = -1;
  for (const p of candidates) {
    if (fs.existsSync(p)) {
      const mtime = fs.statSync(p).mtimeMs;
      if (mtime > bestMtime) {
        bestMtime = mtime;
        bestPath = p;
      }
    }
  }
  return bestPath;
}

function runCppOptimizer(payloadJson) {
  return new Promise((resolve, reject) => {
    const binPath = findCppBinary();
    if (!binPath) {
      reject(
        new Error(
          'Compiled C++ backend executable (budget_optimizer.exe) not found in app resources.'
        )
      );
      return;
    }

    const child = spawn(binPath, ['--mode', 'json-stdin'], {
      cwd: path.dirname(binPath),
      stdio: ['pipe', 'pipe', 'pipe'],
      windowsHide: true,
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
        reject(new Error(`Invalid JSON from C++ backend: ${parseErr.message}`));
      }
    });

    child.stdin.write(payloadJson, 'utf8');
    child.stdin.end();
  });
}

let mainWindow = null;

function createWindow() {
  mainWindow = new BrowserWindow({
    width: 1440,
    height: 920,
    minWidth: 1080,
    minHeight: 720,
    title: 'BudgetOptimizer // CSE 221 Resource Allocation Studio',
    backgroundColor: '#020617',
    autoHideMenuBar: true,
    darkTheme: true,
    show: false,
    webPreferences: {
      preload: path.join(__dirname, 'preload.cjs'),
      contextIsolation: true,
      nodeIntegration: false,
      sandbox: false,
    },
  });

  mainWindow.once('ready-to-show', () => {
    mainWindow.show();
  });

  const devUrl = process.env.ELECTRON_START_URL;
  if (devUrl) {
    mainWindow.loadURL(devUrl);
  } else {
    mainWindow.loadFile(path.join(__dirname, '..', 'dist', 'index.html'));
  }

  mainWindow.on('closed', () => {
    mainWindow = null;
  });
}

ipcMain.handle('optimizer:health', async () => {
  const binPath = findCppBinary();
  return {
    ok: Boolean(binPath),
    binaryPath: binPath,
    engine: 'CSE 221 C++17 Native Binary (Electron IPC)',
  };
});

ipcMain.handle('optimizer:run', async (_event, payload) => {
  const startedAt = performance.now();
  const payloadJson = typeof payload === 'string' ? payload : JSON.stringify(payload);
  const { parsed, binaryPath } = await runCppOptimizer(payloadJson);
  const bridgeRoundTripMs = Number((performance.now() - startedAt).toFixed(2));
  return {
    ...parsed,
    _bridgeMeta: {
      binaryPath,
      bridgeRoundTripMs,
    },
  };
});

app.whenReady().then(() => {
  createWindow();
  app.on('activate', () => {
    if (BrowserWindow.getAllWindows().length === 0) {
      createWindow();
    }
  });
});

app.on('window-all-closed', () => {
  if (process.platform !== 'darwin') {
    app.quit();
  }
});
