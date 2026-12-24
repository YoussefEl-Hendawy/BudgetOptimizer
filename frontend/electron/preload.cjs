const { contextBridge, ipcRenderer } = require('electron');

contextBridge.exposeInMainWorld('desktopApi', {
  isElectron: true,
  health: () => ipcRenderer.invoke('optimizer:health'),
  optimize: (payload) => ipcRenderer.invoke('optimizer:run', payload),
});
