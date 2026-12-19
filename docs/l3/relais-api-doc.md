# Relais d'envoi de courriels

> Source : https://tfressin.fr/elearning/relais-api-doc.php

## À lire avant tout

- **Tests en local** : pendant le développement, envoyez vos courriels avec PHPMailer depuis votre poste. N'utilisez l'API du relais que pour la version en ligne.
- **Quota partagé** : le plafond d'envoi est commun à toute la promotion. Ne testez pas en boucle.
- **Destinataires** : uniquement les adresses @edu.univ-eiffel.fr et @univ-eiffel.fr.

## À quoi ça sert

Render bloque les connexions sortantes d'envoi de courriels (SMTP) sur son offre gratuite. Votre site ne peut donc pas envoyer lui-même ses courriels transactionnels (réinitialisation de mot de passe, code de connexion, etc.). Le relais les envoie à la place de votre site : votre site lui indique le type de message et ses paramètres, le relais envoie le message.

Le courriel envoyé mentionne qu'il provient d'un projet étudiant non officiel de l'Université Gustave Eiffel, et, pour les messages qui font suite à une demande, qu'il peut être ignoré si l'on n'a rien demandé.

## Prérequis

- Renseignez l'URL de votre projet sur la page API relais, en https, avant de générer une clé. Exemple : `https://mon-boggle.onrender.com/`.
- Le lien que votre site transmet (pour les types qui en portent un) doit commencer par l'URL de votre projet : sinon il est refusé.
- Changer ou effacer l'URL du projet révoque la clé : il faut alors en générer une nouvelle depuis le profil.

## Votre clé

- La clé se génère depuis votre profil.
- Le secret n'est affiché qu'une seule fois : copiez-le aussitôt.
- En cas de perte ou de fuite, régénérez la clé depuis le profil : l'ancienne cesse de fonctionner immédiatement. Régénérer la clé ne remet pas les quotas à zéro.
- Ne mettez jamais la clé dans Git et ne la partagez avec aucun autre groupe : elle est personnelle.
- Stockez-la dans les variables d'environnement de votre hébergeur, sous un nom tel que `RELAY_API_KEY` (nom d'exemple, à adapter). Reportez-vous à la documentation de votre hébergeur pour savoir comment l'y ajouter.

## Ce que le relais accepte

- **Adresse** : `https://tfressin.fr/elearning/api/v1/send`
- **Méthode** : POST
- **En-têtes** : `Authorization: Bearer <votre clé>` et `Content-Type: application/json`
- **Corps** : JSON de 2 Ko au plus. Champs communs : `"type"` (obligatoire, le gabarit voulu) et `"to"` (le destinataire). Chaque type ajoute ses propres paramètres.
- Un seul point d'entrée pour tous les types. Sans type, ou avec un type inconnu, la réponse est `400 invalid_type` : il n'y a aucun type par défaut.
- Le sujet, le texte et l'expéditeur sont fixés par le serveur, un seul gabarit par type : vous ne pouvez écrire aucun texte libre. Les champs totalement inconnus (`subject`, `text`…) sont ignorés.
- Un paramètre qui n'appartient pas au gabarit demandé (par exemple `code` avec `password_reset`) est refusé par `400 unexpected_parameter`, même si sa valeur serait valide.
- Le destinataire doit être une adresse universitaire autorisée (domaine @edu.univ-eiffel.fr) ou l'adresse de l'enseignant, faute de quoi la demande est refusée. Le relais ne vérifie pas que l'adresse correspond à un compte de votre site.
- Le relais ne conserve ni le lien ni l'adresse en clair.

## Les six types de messages

| Type | Fonction | Paramètres | Sujet fixe |
|---|---|---|---|
| `password_reset` | Demande de réinitialiser le mot de passe. | `link` | Réinitialisation de votre mot de passe |
| `email_verification` | Demande de confirmer l'adresse e-mail. | `link` | Vérification de votre adresse e-mail |
| `login_code` | Fournit un code à usage unique pour se connecter. | `code` | Votre code de connexion |
| `account_deletion` | Demande de confirmer la suppression du compte. | `link` | Confirmation de la suppression de votre compte |
| `room_invitation` | Invite le destinataire à rejoindre une salle et nomme l'invitant. | `link` et `pseudo` | Invitation à rejoindre une salle |
| `password_changed` | Informe que le mot de passe vient d'être modifié. | aucun | Votre mot de passe a été modifié |

### Détail des paramètres

- **`link`** : chaîne, lien https de 1 024 caractères au plus, qui commence par l'URL de votre projet (lue à chaque appel). Mal formé : `400 invalid_link` ; hors de l'URL du projet : `403 forbidden`.
- **`code`** : chaîne d'exactement 6 chiffres (`"482913"`, zéros initiaux conservés). Un nombre JSON, un espace ou un autre caractère est refusé : `400 invalid_code`. C'est votre site qui génère et vérifie le code ; le relais ne le génère pas, ne le stocke pas et ne le journalise pas. La durée de validité d'un code doit être courte (par exemple 10 minutes) : elle est appliquée par votre site, le relais ne la connaît pas et ne la contrôle pas. Votre site doit aussi stocker le code haché, limiter le nombre d'essais et ne le valider qu'une seule fois : ces protections relèvent de votre site.
- **`pseudo`** : chaîne de 3 à 32 caractères parmi lettres non accentuées, chiffres, tiret et underscore (`jean_dupont-42`). Sinon : `400 invalid_pseudo`. Il apparaît dans le corps du message, jamais dans le sujet, et n'est pas journalisé.
- **Dérogation pour `room_invitation`** : c'est le seul type qui accepte deux paramètres, `link` et `pseudo` (le pseudo de l'invitant), les deux obligatoires. Tous les autres types en portent au plus un.
- Un paramètre obligatoire absent reçoit la même erreur qu'un paramètre invalide. Le message n'est accepté que si tous les paramètres du gabarit sont valides.
- Les quotas sont communs à tous les types : aucun quota par type.

### Exemples de corps JSON (un par type)

```json
{"type":"password_reset","to":"prenom.nom@edu.univ-eiffel.fr","link":"https://mon-boggle.example.test/reset?token=VALEUR"}
{"type":"email_verification","to":"prenom.nom@edu.univ-eiffel.fr","link":"https://mon-boggle.example.test/verify?token=VALEUR"}
{"type":"login_code","to":"prenom.nom@edu.univ-eiffel.fr","code":"482913"}
{"type":"account_deletion","to":"prenom.nom@edu.univ-eiffel.fr","link":"https://mon-boggle.example.test/account/delete?token=VALEUR"}
{"type":"room_invitation","to":"prenom.nom@edu.univ-eiffel.fr","link":"https://mon-boggle.example.test/rooms/join?token=VALEUR","pseudo":"jean_dupont-42"}
{"type":"password_changed","to":"prenom.nom@edu.univ-eiffel.fr"}
```

## Exemple cURL

```bash
curl --max-time 10 -sS -o /dev/null -w "%{http_code}\n" \
  -X POST "https://tfressin.fr/elearning/api/v1/send" \
  -H "Authorization: Bearer ${RELAY_API_KEY}" \
  -H "Content-Type: application/json" \
  --data '{"type":"password_reset","to":"prenom.nom@edu.univ-eiffel.fr","link":"https://mon-boggle.example.test/reset?token=VALEUR"}'
```

`--max-time 10` impose un délai maximal de 10 secondes : sans lui, un relais lent bloquerait votre site. La commande affiche uniquement le code HTTP de la réponse (`202` si le courriel est accepté). La clé est lue dans la variable d'environnement `RELAY_API_KEY`, jamais écrite en clair.

## Exemple PHP

```php
<?php
// Clé lue dans l'environnement, jamais écrite dans le code.
$cle = getenv('RELAY_API_KEY');
if ($cle === false || $cle === '') {
    error_log('Relais : variable RELAY_API_KEY absente');
    // Le message montré à la personne ne dépend jamais du code : voir plus bas.
    exit;
}

$corps = json_encode([
    'type' => 'password_reset',
    'to' => $destinataire,
    'link' => $lienReinitialisation,
], JSON_UNESCAPED_SLASHES);

$ch = curl_init('https://tfressin.fr/elearning/api/v1/send');
curl_setopt_array($ch, [
    CURLOPT_POST => true,
    CURLOPT_POSTFIELDS => $corps,
    CURLOPT_HTTPHEADER => [
        'Authorization: Bearer ' . $cle,
        'Content-Type: application/json',
    ],
    CURLOPT_RETURNTRANSFER => true,
    CURLOPT_TIMEOUT => 10, // délai maximal en secondes
]);
$reponse = curl_exec($ch);
$code = (int) curl_getinfo($ch, CURLINFO_RESPONSE_CODE);
curl_close($ch);

// Le message affiché à la personne est toujours le même, quel que soit le code.
// Le journal du site ne reçoit que le code : jamais le lien ni l'adresse.
if ($reponse === false || $code !== 202) {
    error_log('Relais : code ' . $code);
}
```

## Codes de réponse

| Code | Signification | Erreur (champ `error`) | Que doit faire votre site |
|---|---|---|---|
| 202 | Courriel accepté | champ `status` : `accepted` | Afficher le message neutre. |
| 400 | Requête invalide | `invalid_content_type`, `invalid_json`, `invalid_type`, `invalid_recipient`, `unexpected_parameter`, `invalid_link`, `invalid_code`, `invalid_pseudo` | Afficher le message neutre ; corriger votre code. |
| 401 | Clé refusée | `unauthorized` (clé absente, inconnue ou expirée) | Afficher le message neutre ; vérifier la variable d'environnement. |
| 403 | Interdit | `key_revoked`, `forbidden` (lien hors de l'URL du projet), `https_required` | Afficher le message neutre ; régénérer la clé si elle est révoquée. |
| 403 | URL du projet absente | `no_site_url` | Afficher un message demandant de renseigner l'URL du projet sur la page API relais. |
| 405 | Méthode non autorisée | `method_not_allowed` | Corriger votre code : utiliser POST. |
| 413 | Corps trop volumineux | `payload_too_large` | Corriger votre code : rester sous 2 Ko. |
| 429 | Quota dépassé | `quota_personnel`, `service_saturé`, `too_many_failures` | Afficher le message neutre ; attendre le délai de `Retry-After`. |
| 503 | Service indisponible | `relay_disabled`, `send_failed` | Afficher le message neutre ; ne pas réessayer en boucle. |

- La réponse 429 porte un en-tête `Retry-After`, en secondes entières : respectez ce délai avant tout nouvel essai.
- Le 403 `no_site_url` se distingue du 403 `forbidden` par le champ `error` du corps de la réponse.

### Message neutre

Affichez à la personne qui demande la réinitialisation un message identique, que le compte existe ou non et quel que soit le code (par exemple : « Si un compte correspond, un courriel vient d'être envoyé »). Ne lui montrez jamais le code de retour du relais. Seule exception : le message sur l'URL du projet pour le 403 `no_site_url`, destiné au titulaire du site et non au joueur.

## Ce que le relais fait et ne fait pas

- **Vous choisissez le lien.** Le chemin et les paramètres (par exemple le jeton) sont libres, à condition que le lien commence par l'URL de votre projet. Le relais ne contrôle pas ce qui suit cette adresse : ne mettez jamais de donnée sensible (adresse, mot de passe) dans le lien.
- **Le relais ne gère aucun jeton.** Il ne crée pas de jeton, ne fixe pas sa durée, ne vérifie pas qu'il n'est utilisé qu'une fois et ne génère ni ne vérifie les codes à usage unique du type `login_code` : il se contente de les transmettre sans les conserver. Tout cela relève de votre site.
- **Ce que signifie 202.** Le serveur d'envoi a accepté le message. Cela ne garantit ni la remise dans la boîte du destinataire, ni que le lien a été ouvert.
- **Savoir si le lien a été cliqué.** Le relais ne suit pas les clics, et n'ajoute aucun pixel ni redirection. C'est à votre site de constater l'utilisation du lien (par exemple lorsque le jeton est consommé).
- Un rebond (adresse inexistante, refus du destinataire) n'est pas renvoyé à votre site : il arrive dans la boîte d'envoi de l'université.

## Recommandations pour votre site

- Un jeton aléatoire et long, stocké haché, utilisable une seule fois, valable peu de temps (par exemple 30 minutes).
- Un message neutre à la personne qui demande la réinitialisation, identique que le compte existe ou non.
- Aucune donnée personnelle dans l'URL du lien.

## Quotas et règles d'usage

| Portée | Limite |
|---|---|
| Par étudiant, toutes ses clés confondues : rafale | 5 demandes par minute |
| Par étudiant, toutes ses clés confondues : 24 h glissantes | 30 envois |
| Par destinataire, toutes clés confondues | 30 par 24 h |
| Ensemble du service | 300 par 24 h |
| Échecs d'authentification, par adresse IP | 20 par 10 minutes |

- Les fenêtres sont glissantes : 24 h correspondent à 86 400 secondes écoulées.
- Un refus 429 ne compte dans aucun quota, mais relancer en boucle est interdit.
- Une demande invalide (400, 403, 413) ne consomme aucun quota.
- Les destinataires sont limités aux adresses universitaires autorisées : un site ne peut pas écrire à des joueurs extérieurs à l'université.
- Une clé est personnelle et ne se partage pas. Il n'y a pas de clé de groupe : chaque membre d'un groupe génère sa propre clé depuis son profil.
- Votre site peut être hébergé où vous voulez (Render ou ailleurs) : le relais accepte tout lien `https://` commençant par l'URL du projet que vous avez déclarée.
- **Expiration** : les clés expirent le **15 janvier 2027**, en fin de journée (heure de Paris). Après cette date, le relais répond 401. Seul l'enseignant peut prolonger une clé.
