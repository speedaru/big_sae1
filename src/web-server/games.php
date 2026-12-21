<?php
// games.php - list of games

require __DIR__ . '/session.php';
require_once __DIR__ . '/functions.php';

requireLogin();

// fake games until the engine is plugged in
$games = [
    ['date' => '20/12/2026', 'grid' => '4 × 4', 'players' => 3, 'score' => 42],
    ['date' => '18/12/2026', 'grid' => '5 × 5', 'players' => 2, 'score' => 67],
    ['date' => '15/12/2026', 'grid' => '4 × 4', 'players' => 1, 'score' => 29],
];
?>
<!DOCTYPE html>
<html lang="fr">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>Boggle - Mes parties</title>
    <link rel="stylesheet" href="style.css">
</head>
<body>
    <?php require __DIR__ . '/header.php'; ?>

    <main>
        <h1>Bonjour <?= e($_SESSION['username']) ?></h1>

        <p><a class="button" href="new-game.php">Nouvelle partie</a></p>

        <table>
            <caption>Mes dernières parties</caption>
            <tr>
                <th scope="col">Date</th>
                <th scope="col">Grille</th>
                <th scope="col">Joueurs</th>
                <th scope="col">Score</th>
            </tr>
            <?php foreach ($games as $game): ?>
                <tr>
                    <td><?= e($game['date']) ?></td>
                    <td><?= e($game['grid']) ?></td>
                    <td><?= $game['players'] ?></td>
                    <td><?= $game['score'] ?></td>
                </tr>
            <?php endforeach; ?>
        </table>
    </main>

    <?php require __DIR__ . '/footer.php'; ?>
</body>
</html>
