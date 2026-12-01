const {test} = require('node:test');
const assert = require('node:assert/strict');
const crypto = require('node:crypto');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const {spawnSync} = require('node:child_process');

test('release verification authenticates the installer and portable archive', t => {
  const root = fs.mkdtempSync(path.join(os.tmpdir(), 'Tempos.ReleaseTests.'));
  t.after(() => fs.rmSync(root, {recursive:true, force:true}));
  const assets = path.join(root,'artifacts');
  const scripts = path.join(root,'scripts');
  const resources = path.join(root,'resources');
  for (const dir of [assets,scripts,resources]) fs.mkdirSync(dir);
  for (const script of ['sign-update.cjs','release-assets.cjs'])
    fs.copyFileSync(path.join(__dirname,'..','scripts',script), path.join(scripts,script));
  const {privateKey,publicKey} = crypto.generateKeyPairSync('ed25519');
  const raw = Buffer.from(publicKey.export({format:'jwk'}).x,'base64url').toString('hex');
  fs.writeFileSync(path.join(resources,'update-public-key.txt'),raw);
  const version = '1.2.3', base = 'Tempos-'+version+'-win-x64';
  const write = (name,data) => fs.writeFileSync(path.join(assets,name),data);
  const hash = text => crypto.createHash('sha256').update(text).digest('hex');
  write('Tempos.exe',raw);
  write(base+'.exe','installer');
  write(base+'.zip','portable');
  write(base+'-update.zip','patch');
  write('installer-package.json',JSON.stringify({version,payload:assets,executableSha256:hash(raw),
    updateZip:base+'-update.zip',updateZipSha256:hash('patch'),sha256:hash('installer'),inputZipSha256:hash('portable')}));
  function checksum(file,value) { write(file+'.sha256',hash(value)+'  '+file+'\n'); }
  checksum(base+'.exe','installer');
  checksum(base+'.zip','portable');
  const sign = () => spawnSync(process.execPath,[path.join(scripts,'sign-update.cjs'),'-'],
    {input:privateKey.export({format:'pem',type:'pkcs8'}), encoding:'utf8'});
  const verify = (...args) => spawnSync(process.execPath,[path.join(scripts,'release-assets.cjs'),assets,version,...args],
    {encoding:'utf8'});
  for (const result of [sign(),verify('--write-sums'),verify(),verify('--installer-only')])
    assert.equal(result.status,0,result.stderr);
  for (const [file,original] of [[base+'.exe','installer'],[base+'.zip','portable']]) {
    write(file,'different fixture');
    checksum(file,'different fixture');
    assert.match(verify('--write-sums').stderr,/differs from trusted hash/);
    if (file.endsWith('.exe')) assert.match(verify('--installer-only').stderr,/differs from trusted hash/);
    assert.match(sign().stderr,/changed after packaging/);
    write(file,original);
    checksum(file,original);
  }
});
