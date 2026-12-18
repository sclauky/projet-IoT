'use strict';
// Serveur Simon (tourne sur le Mac) :
//  - client MQTT du broker Mosquitto : parle à l'objet ESP32 via les topics simon/...
//  - héberge la logique du jeu et les scores
//  - sert la page web et la tient à jour en WebSocket
// Protocole et topics : voir ../protocole.md

const http = require('http');
const fs = require('fs');
const path = require('path');
const os = require('os');
const mqtt = require('mqtt');
const { WebSocketServer } = require('ws');
const { Jeu } = require('./game');

const PORT = Number(process.env.PORT) || 3000;
const MQTT_URL = process.env.MQTT_URL || 'mqtt://localhost:1883';
const FICHIER_DONNEES = process.env.DONNEES || path.join(__dirname, 'donnees.json');
const PAGE = path.join(__dirname, 'public', 'index.html');

const T = {
  objetStatut: 'simon/objet/statut',
  objetBouton: 'simon/objet/bouton',
  cmdLed: 'simon/objet/cmd/led',
  cmdErreur: 'simon/objet/cmd/erreur',
  cmdMode: 'simon/objet/cmd/mode',
  jeuEtat: 'simon/jeu/etat',
  jeuCmd: 'simon/jeu/cmd/',          // + lancer | appui | reset
  serveurStatut: 'simon/serveur/statut',
};

// ---------- Stockage des scores ----------
function charger() {
  try { return JSON.parse(fs.readFileSync(FICHIER_DONNEES, 'utf8')); } catch { return null; }
}
function sauver(donnees) {
  try { fs.writeFileSync(FICHIER_DONNEES, JSON.stringify(donnees)); }
  catch (e) { console.error('Sauvegarde impossible :', e.message); }
}

// ---------- MQTT ----------
let objet = null;   // { nom, fw, ip } quand l'objet est en ligne, sinon null
let brokerOk = false;

const client = mqtt.connect(MQTT_URL, {
  clientId: 'simon-serveur',
  username: process.env.MQTT_USER || undefined,
  password: process.env.MQTT_PASS || undefined,
  reconnectPeriod: 2000,
  keepalive: 15,
  queueQoSZero: false,   // pas de commandes périmées envoyées en rafale après une coupure
  will: {
    topic: T.serveurStatut,
    payload: JSON.stringify({ etat: 'hors_ligne' }),
    qos: 1,
    retain: true,
  },
});

function publier(topic, obj, { retain = false, qos = 0 } = {}) {
  if (!client.connected) return;
  client.publish(topic, JSON.stringify(obj), { retain, qos });
}

client.on('connect', () => {
  brokerOk = true;
  console.log(`Connecté au broker MQTT ${MQTT_URL}`);
  client.subscribe([T.objetStatut, T.objetBouton, T.jeuCmd + '#'], { qos: 1 }, (err) => {
    if (err) console.error('Abonnement impossible :', err.message);
  });
  publier(T.serveurStatut, { etat: 'en_ligne' }, { retain: true, qos: 1 });
  publier(T.cmdMode, { nom: jeu.etat === 'attente' ? 'attente' : 'jeu' }, { retain: true, qos: 1 });
  diffuserEtat();
});
client.on('reconnect', () => { if (brokerOk) console.warn('Broker MQTT perdu, nouvelle tentative…'); brokerOk = false; });
client.on('error', (e) => { if (e.message) console.warn('MQTT :', e.message); });

function lireJson(payload) {
  if (payload.length === 0) return {};
  try {
    const m = JSON.parse(payload.toString());
    return m && typeof m === 'object' ? m : null;
  } catch { return null; }
}

client.on('message', (topic, payload) => {
  const m = lireJson(payload);
  if (m === null) { console.warn(`Message ignoré sur ${topic} (JSON invalide)`); return; }

  if (topic === T.objetStatut) {
    if (m.etat === 'en_ligne') {
      objet = { nom: String(m.nom || 'objet').slice(0, 32), fw: String(m.fw || '?').slice(0, 16), ip: String(m.ip || '').slice(0, 45) };
      console.log(`Objet « ${objet.nom} » en ligne (firmware ${objet.fw}, ${objet.ip})`);
    } else {
      objet = null;
      console.log('Objet hors ligne');
    }
    diffuserEtat();
  } else if (topic === T.objetBouton) {
    if (!Number.isInteger(m.b) || m.b < 0 || m.b > 3) return;
    if (m.etat === 'down') { ledMiroir(m.b, true); jeu.appui(m.b, 'objet'); }
    else if (m.etat === 'up') ledMiroir(m.b, false);
  } else if (topic.startsWith(T.jeuCmd)) {
    commande(topic.slice(T.jeuCmd.length), m);
  }
});

// Commandes de jeu : même point d'entrée pour MQTT et pour la page web
function commande(nom, m) {
  if (nom === 'lancer') jeu.lancer();
  else if (nom === 'appui') jeu.appui(m.b, 'web');
  else if (nom === 'reset') jeu.reinitialiserScores();
}

// ---------- Pages web ----------
const wssWeb = new WebSocketServer({ noServer: true, maxPayload: 1024 });

function diffuserWeb(msg) {
  const texte = JSON.stringify(msg);
  for (const c of wssWeb.clients) if (c.readyState === 1) c.send(texte);
}

function etatPublic() {
  return {
    ...jeu.etatPublic(),
    objet: objet ? { connecte: true, ...objet } : { connecte: false },
  };
}

function diffuserEtat() {
  const etat = etatPublic();
  diffuserWeb({ type: 'etat', ...etat });
  publier(T.jeuEtat, etat, { retain: true, qos: 1 });   // consultable par tout client MQTT
}

// Miroir des LEDs de l'objet sur la page
const minuteurs = [null, null, null, null];
function ledMiroir(b, on, ms) {
  clearTimeout(minuteurs[b]);
  diffuserWeb({ type: 'led', b, on });
  if (on && ms) minuteurs[b] = setTimeout(() => diffuserWeb({ type: 'led', b, on: false }), ms);
}

wssWeb.on('connection', (ws) => {
  ws.vivant = true;
  ws.on('pong', () => { ws.vivant = true; });
  ws.on('message', (data) => {
    ws.vivant = true;
    const m = lireJson(data);
    if (!m) return;
    if (['lancer', 'appui', 'reset'].includes(m.type)) commande(m.type, m);
  });
  ws.on('error', () => {});
  ws.send(JSON.stringify({ type: 'etat', ...etatPublic() }));
});

setInterval(() => {
  for (const ws of wssWeb.clients) {
    if (!ws.vivant) { ws.terminate(); continue; }
    ws.vivant = false;
    ws.ping();
  }
}, 5000);

// ---------- Jeu ----------
const jeu = new Jeu({
  led(b, ms) { publier(T.cmdLed, { b, ms }); ledMiroir(b, true, ms); },
  erreur() { publier(T.cmdErreur, {}); diffuserWeb({ type: 'erreur' }); },
  mode(nom) { publier(T.cmdMode, { nom }, { retain: true, qos: 1 }); },
  changement: diffuserEtat,
  charger,
  sauver,
});

// ---------- HTTP (page web) ----------
const serveur = http.createServer((req, res) => {
  const chemin = (req.url || '').split('?')[0];
  if (req.method === 'GET' && (chemin === '/' || chemin === '/index.html')) {
    fs.readFile(PAGE, (err, data) => {
      if (err) { res.writeHead(500); res.end('Page introuvable'); return; }
      res.writeHead(200, { 'Content-Type': 'text/html; charset=utf-8', 'Cache-Control': 'no-store' });
      res.end(data);
    });
  } else if (req.method === 'GET' && chemin === '/api/etat') {
    res.writeHead(200, { 'Content-Type': 'application/json', 'Cache-Control': 'no-store' });
    res.end(JSON.stringify(etatPublic()));
  } else {
    res.writeHead(404);
    res.end('Introuvable');
  }
});

serveur.on('upgrade', (req, socket, head) => {
  const chemin = (req.url || '').split('?')[0];
  if (chemin !== '/web') { socket.destroy(); return; }
  wssWeb.handleUpgrade(req, socket, head, (ws) => wssWeb.emit('connection', ws, req));
});

serveur.listen(PORT, '0.0.0.0', () => {
  console.log(`Page web servie sur le port ${PORT} :`);
  console.log(`  http://localhost:${PORT}`);
  for (const liste of Object.values(os.networkInterfaces())) {
    for (const a of liste || []) {
      if (a.family === 'IPv4' && !a.internal) console.log(`  http://${a.address}:${PORT}   (cette IP va dans BROKER_IP_SECOURS)`);
    }
  }
  console.log(`Nom de l'hôte : ${os.hostname()}  (pour BROKER_NOM : scutil --get LocalHostName)`);
  console.log(`Broker MQTT visé : ${MQTT_URL}`);
});

process.on('SIGINT', () => {
  console.log('\nArrêt.');
  if (client.connected) {
    publier(T.serveurStatut, { etat: 'hors_ligne' }, { retain: true, qos: 1 });
    client.end(false, () => process.exit(0));
    setTimeout(() => process.exit(0), 500);
  } else {
    process.exit(0);
  }
});
