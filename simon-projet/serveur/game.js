'use strict';
// Logique du jeu Simon. Aucune dépendance réseau : tout passe par les fonctions de `sorties`.
//
// sorties = {
//   led(b, ms)      allume la LED b avec sa note pendant ms (objet + miroir page web)
//   erreur()        animation de défaite
//   mode(nom)       'attente' | 'jeu'
//   changement()    l'état public a changé -> diffuser aux pages
//   charger()       -> { meilleur, historique } | null
//   sauver(donnees)
// }

const MAX_SEQ = 50;
const TEMPO = {
  depart: 3,        // nombre de LEDs de la première séquence
  allumeMax: 600,   // durée d'un pas au début (ms)
  allumeMin: 130,   // la séquence accélère jusqu'à cette valeur
  gainAllume: 35,   // ms gagnées à chaque LED ajoutée
  pause: 250,       // pause entre deux pas au début
  pauseMin: 70,
  gainPause: 12,
  avantSeq: 800,    // pause avant de (re)jouer la séquence
  timeout: 5000,    // temps max pour appuyer
  erreur: 1800,     // durée de l'animation de défaite
  retourLed: 250,   // durée LED + son pour un appui à distance
};

class Jeu {
  constructor(sorties, tempo = {}) {
    this.s = sorties;
    this.t = { ...TEMPO, ...tempo };
    const sauve = sorties.charger() || {};
    this.meilleur = Number.isInteger(sauve.meilleur) ? sauve.meilleur : 0;
    this.historique = Array.isArray(sauve.historique)
      ? sauve.historique.filter(Number.isInteger).slice(-10)
      : [];
    this.etat = 'attente';
    this.seq = [];
    this.score = 0;
    this.idx = 0;
    this.timer = null;
  }

  etatPublic() {
    return {
      etat: this.etat,
      score: this.score,
      meilleur: this.meilleur,
      manche: this.seq.length,
      historique: this.historique,
    };
  }

  // ---------- Actions venant de l'extérieur ----------

  lancer() {
    if (this.etat !== 'attente') return false;
    this.seq = [];
    this.score = 0;
    this.idx = 0;
    for (let i = 0; i < this.t.depart; i++) this._ajouterPas();
    this.s.mode('jeu');
    this._changer('montre');
    this._planifier(this.t.avantSeq, () => this._montrerPas());
    return true;
  }

  // source : 'objet' (bouton physique) ou 'web' (bouton virtuel)
  appui(b, source) {
    if (!Number.isInteger(b) || b < 0 || b > 3) return;

    if (this.etat === 'attente') {
      if (source === 'objet') this.lancer();      // un bouton physique lance la partie
      else this.s.led(b, this.t.retourLed);       // page web : jeu libre (LED + son)
      return;
    }
    if (this.etat !== 'saisie') return;           // pendant la séquence, on ignore

    if (source === 'web') this.s.led(b, this.t.retourLed);   // retour LED + son sur l'objet
    if (b !== this.seq[this.idx]) { this._perdre(); return; }

    this.idx++;
    if (this.idx >= this.seq.length) {
      this.score++;
      this._changer('manche_gagnee');
      this._planifier(this.t.avantSeq, () => {
        this._ajouterPas();
        this.idx = 0;
        this._changer('montre');
        this._montrerPas();
      });
    } else {
      this._armerTimeout();
    }
  }

  reinitialiserScores() {
    this.meilleur = 0;
    this.historique = [];
    this._sauver();
    this.s.changement();
  }

  // ---------- Interne ----------

  _planifier(ms, fn) {
    clearTimeout(this.timer);
    this.timer = setTimeout(fn, ms);
  }

  _changer(etat) {
    this.etat = etat;
    this.s.changement();
  }

  _ajouterPas() {
    // Au-delà de MAX_SEQ la séquence ne grandit plus
    if (this.seq.length < MAX_SEQ) this.seq.push(Math.floor(Math.random() * 4));
  }

  _duree() {
    const extra = this.seq.length - this.t.depart;
    return Math.max(this.t.allumeMin, this.t.allumeMax - this.t.gainAllume * extra);
  }

  _pausePas() {
    const extra = this.seq.length - this.t.depart;
    return Math.max(this.t.pauseMin, this.t.pause - this.t.gainPause * extra);
  }

  _montrerPas() {
    const ms = this._duree();
    this.s.led(this.seq[this.idx], ms);
    this._planifier(ms + this._pausePas(), () => {
      this.idx++;
      if (this.idx >= this.seq.length) this._debutSaisie();
      else this._montrerPas();
    });
  }

  _debutSaisie() {
    this.idx = 0;
    this._changer('saisie');
    this._armerTimeout();
  }

  _armerTimeout() {
    this._planifier(this.t.timeout, () => this._perdre());
  }

  _perdre() {
    this.s.erreur();
    if (this.score > this.meilleur) this.meilleur = this.score;
    this.historique.push(this.score);
    if (this.historique.length > 10) this.historique.shift();
    this._sauver();
    this._changer('perdu');
    this._planifier(this.t.erreur, () => {
      this.s.mode('attente');
      this._changer('attente');
    });
  }

  _sauver() {
    this.s.sauver({ meilleur: this.meilleur, historique: this.historique });
  }
}

module.exports = { Jeu, TEMPO, MAX_SEQ };
