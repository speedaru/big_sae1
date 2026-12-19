<?php
// index.php - home page

require __DIR__ . '/db.php';
require __DIR__ . '/session.php';
require_once __DIR__ . '/functions.php';

$playerCount = $pdo->query('SELECT COUNT(*) FROM player')->fetchColumn();
?>
<!DOCTYPE html>
<html lang="fr">
<head>
    <meta charset="UTF-8">
    <title>Boggle</title>
</head>
<body>
    <h1>Boggle</h1>
    <p>Base de données connectée, joueurs : <?= e((string) $playerCount) ?></p>
</body>
</html>
