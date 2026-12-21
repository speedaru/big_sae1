<?php
// new-game.php - placeholder for the game

require __DIR__ . '/session.php';
require_once __DIR__ . '/functions.php';

requireLogin();
?>
<!DOCTYPE html>
<html lang="fr">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>Boggle - Nouvelle partie</title>
    <link rel="stylesheet" href="style.css">
</head>
<body>
    <?php require __DIR__ . '/header.php'; ?>

    <main>
        <h1>Grille en préparation</h1>
        <p>La partie commence bientôt.</p>
        <p><a href="games.php">Retour à mes parties</a></p>
    </main>

    <?php require __DIR__ . '/footer.php'; ?>
</body>
</html>
