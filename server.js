// Backend (JavaScript): only connects the web page to the C++ engine
const http = require('http');
const fs = require('fs');
const path = require('path');
const readline = require('readline');
const { execFile, spawn } = require('child_process');

const ENGINE = path.join(__dirname, process.platform === 'win32' ? 'engine.exe' : 'engine');
let running = false;
let workerCount = 1;
let live = { workers: [], queue: [] }; // latest line printed by the engine

// Run a short C++ command and return what it prints
function engine(args) {
  return new Promise((done, fail) => {
    execFile(ENGINE, args, (error, output, message) => {
      if (error) fail(new Error(message.trim() || error.message));
      else done(output);
    });
  });
}

// Start a scheduling run. It continues while the page keeps asking for updates
function startRun(args) {
  return new Promise((done, fail) => {
    const child = spawn(ENGINE, ['run', ...args]);
    let message = '';
    running = true;
    child.stderr.on('data', (text) => { message += text; });
    readline.createInterface({ input: child.stdout }).on('line', (line) => {
      live = JSON.parse(line);
      done(); // the first line means the run has started
    });
    child.on('error', (error) => { running = false; fail(error); });
    child.on('close', (code) => {
      running = false;
      if (code === 0) done();
      else fail(new Error(message.trim() || 'The engine stopped unexpectedly'));
    });
  });
}

async function state() {
  const busy = running;
  const saved = JSON.parse(await engine(['state']));
  return { running: busy, workerCount, ...live, ...saved };
}

// Which C++ command each web request runs
async function action(url, form) {
  if (running) throw new Error('Please wait until the run finishes');
  const values = (...names) => names.map((name) => form.get(name) || '');

  if (url === '/api/add') await engine(['add', ...values('name', 'priority', 'arrival', 'burst')]);
  else if (url === '/api/delete') await engine(['delete', ...values('id')]);
  else if (url === '/api/reset') {
    await engine(['reset']);
    live = { workers: [], queue: [] };
  } else if (url === '/api/run') {
    const args = values('algorithm', 'quantum', 'workers');
    const previous = workerCount;
    workerCount = Number(args[2]);
    await startRun(args).catch((error) => { workerCount = previous; throw error; });
  } else throw new Error('Unknown request');
}

function readBody(request) {
  return new Promise((done, fail) => {
    let body = '';
    request.on('data', (part) => {
      body += part;
      if (body.length > 10000) request.destroy();
    });
    request.on('end', () => done(body));
    request.on('error', fail);
  });
}

function reply(response, status, type, body) {
  response.writeHead(status, { 'Content-Type': `${type}; charset=utf-8`, 'Cache-Control': 'no-store' });
  response.end(body);
}

const server = http.createServer(async (request, response) => {
  try {
    const { method, url } = request;
    if (method === 'GET' && url === '/') {
      reply(response, 200, 'text/html', fs.readFileSync(path.join(__dirname, 'index.html')));
    } else if (method === 'GET' && url === '/api/state') {
      reply(response, 200, 'application/json', JSON.stringify(await state()));
    } else if (method === 'POST') {
      await action(url, new URLSearchParams(await readBody(request)));
      reply(response, 200, 'text/plain', '');
    } else {
      reply(response, 404, 'text/plain', 'Not found');
    }
  } catch (error) {
    reply(response, 400, 'text/plain', error.message);
  }
});

server.listen(8080, '127.0.0.1', () => console.log('Open http://localhost:8080 in your browser'));
