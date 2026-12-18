'use strict';
// Simulateur d'objet : parle le même protocole MQTT que l'ESP32 (voir ../protocole.md).
// Sert à tester le serveur et la page web sans la carte.
//
//   node simulateur.js                  touches 1 à 4 = boutons physiques simulés
//   node simulateur.js --bot            joue tout seul sans faute
//   node simulateur.js --bot --faute=5  se trompe volontairement à la manche de 5 LEDs
//   options : --url=mqtt://192.168.1.20:1883

const mqtt = require('mqtt');

const args = process.argv.slice(2);
const opt = (nom, defaut) => {
  const a = args.find((x) => x.startsWith(`--${nom}=`));
  return a ? a.split('=')[1] : defaut;
};
const BOT = args.includes('--bot');
const FAUTE = Number(opt('faute', 0));
const URL = opt('url', 'mqtt://localhost:1883');
const NOMS = ['rouge', 'vert', 'bleu', 'jaune'];

const T_STATUT = 'simon/objet/statut';
const T_BOUTON = 'simon/objet/bouton';

let sequence = [];       // pas reçus pendant la séquence (mode bot)
let minuteurFin = null;
let rejoue = false;

const client = mqtt.connect(URL, {
  clientId: 'simon-simulateur',
  reconnectPeriod: 2000,
  keepalive: 15,
  will: { topic: T_STATUT, payload: JSON.stringify({ etat: 'hors_ligne' }), qos: 1, retain: true },
});

const publier = (topic, obj, opts = {}) => client.connected && client.publish(topic, JSON.stringify(obj), opts);
const attendre = (ms) => new Promise((r) => setTimeout(r, ms));

async function appuyer(b, duree = 120) {
  console.log(`  → bouton ${NOMS[b]} (down)`);
  publier(T_BOUTON, { b, etat: 'down' });
  await attendre(duree);
  publier(T_BOUTON, { b, etat: 'up' });
}

async function rejouer(pas) {
  rejoue = true;
  const manche = pas.length;
  console.log(`  [bot] je rejoue ${manche} pas : ${pas.map((b) => NOMS[b]).join(' ')}`);
  for (let i = 0; i < pas.length; i++) {
    let b = pas[i];
    if (FAUTE && manche === FAUTE && i === pas.length - 1) b = (b + 1) % 4;   // erreur volontaire
    await appuyer(b);
    await attendre(150);
  }
  rejoue = false;
}

client.on('connect', () => {
  console.log('Connecté au broker');
  client.subscribe('simon/objet/cmd/#', { qos: 1 });
  publier(T_STATUT, { etat: 'en_ligne', nom: 'simulateur', fw: 'sim-2.0', ip: '127.0.0.1' }, { retain: true, qos: 1 });
});
client.on('error', (e) => e.message && console.warn('MQTT :', e.message));

client.on('message', (topic, payload) => {
  let m = {};
  try { if (payload.length) m = JSON.parse(payload.toString()); } catch { console.warn('JSON invalide sur', topic); return; }

  if (topic === 'simon/objet/cmd/led') {
    console.log(`LED ${NOMS[m.b]} ${m.ms} ms`);
    if (BOT && !rejoue) {
      sequence.push(m.b);
      clearTimeout(minuteurFin);
      // plus de pas pendant 900 ms = séquence terminée
      minuteurFin = setTimeout(() => { const s = sequence; sequence = []; rejouer(s); }, 900);
    }
  } else if (topic === 'simon/objet/cmd/erreur') {
    console.log('ERREUR (clignotement)');
    sequence = [];
    clearTimeout(minuteurFin);
  } else if (topic === 'simon/objet/cmd/mode') {
    console.log(`MODE ${m.nom}`);
    if (m.nom === 'attente') { sequence = []; clearTimeout(minuteurFin); }
  }
});

if (!BOT && process.stdin.isTTY) {
  console.log('Touches 1 à 4 = boutons rouge, vert, bleu, jaune. Ctrl+C pour quitter.');
  process.stdin.setRawMode(true);
  process.stdin.resume();
  process.stdin.on('data', (k) => {
    const c = k.toString();
    if (c === '\u0003') { publier(T_STATUT, { etat: 'hors_ligne' }, { retain: true, qos: 1 }); setTimeout(() => process.exit(0), 200); }
    if ('1234'.includes(c) && c.length === 1) appuyer(Number(c) - 1);
  });
}
