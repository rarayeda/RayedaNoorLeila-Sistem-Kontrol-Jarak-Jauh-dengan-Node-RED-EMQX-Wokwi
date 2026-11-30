const path = require('path');
module.exports = {
  uiPort: 1880,
  httpAdminRoot: '/red',
  httpNodeRoot: '/',
  flowFile: 'flows.json',
  userDir: path.resolve(__dirname, '../.runtime'),
  credentialSecret: process.env.NODE_RED_CREDENTIAL_SECRET || 'ganti-jika-digunakan-untuk-publik',
  editorTheme: { projects: { enabled: false } },
  diagnostics: { enabled: false },
  logging: { console: { level: 'info', metrics: false, audit: false } }
};
