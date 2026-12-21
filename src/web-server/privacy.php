<?php
// privacy.php - what the site stores

require __DIR__ . '/session.php';
require_once __DIR__ . '/functions.php';
?>
<!DOCTYPE html>
<html lang="fr">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>Boggle - Confidentialité</title>
    <link rel="stylesheet" href="style.css">
</head>
<body>
    <?php require __DIR__ . '/header.php'; ?>

    <main>
        <h1>Confidentialité</h1>

        <h2>Ce que le site enregistre</h2>
        <ul>
            <li>Votre pseudo et votre adresse e-mail.</li>
            <li>Une empreinte de votre mot de passe, jamais le mot de passe lui-même.</li>
            <li>La date de création du compte et de dernière connexion.</li>
            <li>En cas d’échec de connexion, une empreinte de l’adresse e-mail et de l’adresse IP, pour bloquer les essais répétés. Elle est effacée après une heure, à la tentative de connexion suivante.</li>
            <li>Pour un mot de passe oublié, une empreinte du lien envoyé, qui expire après 30 minutes.</li>
        </ul>

        <h2>À quoi servent ces données</h2>
        <p>Uniquement à faire fonctionner votre compte. Elles ne sont ni vendues ni utilisées pour de la publicité. Votre adresse e-mail est transmise au service d’envoi de courriels de l’université quand vous demandez un nouveau mot de passe.</p>

        <h2>Cookie</h2>
        <p>Un seul cookie, nécessaire pour rester connecté. Aucun suivi.</p>

        <h2>Vos droits</h2>
        <p>Vous pouvez demander à consulter, corriger ou supprimer votre compte en écrivant à <a href="mailto:<?= e(CONTACT_EMAIL) ?>"><?= e(CONTACT_EMAIL) ?></a>.</p>
    </main>

    <?php require __DIR__ . '/footer.php'; ?>
</body>
</html>
