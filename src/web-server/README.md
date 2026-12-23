# Boggle en ligne: serveur web (module L3)

Partie PHP du jeu de Boggle en ligne: création de compte, connexion et réinitialisation du mot de passe. La liste des parties est fictive pour le moment.

Site en ligne: <https://saeboggle.duckdns.org/>

## Fonctionnalités

- Page d'accueil présentant le jeu.
- Création de compte (pseudo, adresse e-mail, mot de passe de 12 caractères minimum saisi deux fois).
- Connexion et déconnexion, avec blocage temporaire après plusieurs échecs.
- Réinitialisation du mot de passe par courriel (lien valable 30 minutes, utilisable une seule fois).
- Liste des parties (données en dur) et bouton "Nouvelle partie" vers une page provisoire, après connexion.
- Page "Confidentialité".

## Prérequis

- PHP 8.1 ou plus, avec les extensions `pdo_pgsql`, `mbstring`, `openssl` et `curl` (`curl` sert à l'API relais, en ligne).
- PostgreSQL, avec le schéma du module L2 (`src/db/`).

PHPMailer est déjà inclus dans `phpmailer/` : Composer n'est pas nécessaire.

## Installation en local

1. Créer la base, puis charger le schéma depuis `src/db/` :

    ```
    createdb boggle_dev
    psql -v ON_ERROR_STOP=1 -d boggle_dev -f setup.sql
    ```

    Attention : `setup.sql` supprime et recrée le schéma `boggle`.

2. Dans `src/web-server/`, copier `.env.example` en `.env.local` et le compléter. Ce fichier n'est jamais versionné.

3. Toujours dans `src/web-server/`, lancer le serveur :

    ```
    php -S localhost:8000
    ```

4. Ouvrir <http://localhost:8000>.

## Configuration

En local, les valeurs sont lues dans `.env.local`. En ligne, ce fichier n'existe pas : ce sont des variables d'environnement.

| Variable | Rôle |
|---|---|
| `DB_HOST`, `DB_PORT`, `DB_NAME`, `DB_USER`, `DB_PASS` | Connexion à PostgreSQL |
| `DB_SSLMODE` | Chiffrement de la connexion à la base (`require` par défaut en ligne) |
| `APP_SECRET` | Long texte aléatoire, pour les empreintes des tentatives de connexion |
| `APP_URL` | Adresse du site, utilisée dans les liens envoyés par courriel |
| `SMTP_USER`, `SMTP_PASS` | Compte de messagerie universitaire, pour les envois en local |
| `RELAY_API_KEY` | Clé de l'API relais, uniquement en ligne |

Pour générer `APP_SECRET`:

```
php -r "echo bin2hex(random_bytes(32)), PHP_EOL;"
```

## Envoi des courriels

`mail.php` choisit la méthode selon la configuration :

- si `RELAY_API_KEY` est renseignée, le courriel passe par l'API relais de l'enseignant ;
- sinon, il est envoyé avec PHPMailer par le serveur SMTP de l'université.

## Mise en ligne

- Servir le site en HTTPS.
- Définir les variables d'environnement hors du dossier web, et ne pas y copier `.env.local`.
- Interdire l'accès direct aux dossiers `classes/` et `phpmailer/`.
- Désactiver l'affichage des erreurs PHP (`display_errors`).

## Organisation des fichiers

| Fichier | Contenu |
|---|---|
| `index.php` | Page d'accueil |
| `register.php`, `login.php`, `logout.php` | Création de compte, connexion, déconnexion |
| `forgot-password.php`, `reset-password.php` | Réinitialisation du mot de passe |
| `games.php`, `new-game.php` | Liste des parties et page provisoire |
| `privacy.php` | Données enregistrées par le site |
| `db.php`, `session.php`, `functions.php` | Base de données, session, fonctions communes (échappement, CSRF) |
| `lockout.php` | Limite des échecs de connexion |
| `mail.php` | Envoi des courriels |
| `classes/User.php` | Compte joueur |
| `header.php`, `footer.php` | Haut et bas de chaque page |
| `style.css`, `colors.css` | Mise en forme |
| `password.js`, `images/` | Bouton pour afficher le mot de passe (icônes [Lucide](https://lucide.dev), licence ISC) |
