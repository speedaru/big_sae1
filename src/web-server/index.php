<?php
// index.php - home page

require __DIR__ . '/session.php';
require_once __DIR__ . '/functions.php';

if (isset($_SESSION['playerId'])) {
    header('Location: games.php');
    exit;
}

// decorative grid
$letters = ['M', 'O', 'T', 'S', 'R', 'A', 'I', 'E', 'L', 'U', 'N', 'O', 'J', 'E', 'U', 'X'];
?>
<!DOCTYPE html>
<html lang="fr">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>Boggle en ligne</title>
    <link rel="stylesheet" href="style.css">
</head>
<body>
    <?php require __DIR__ . '/header.php'; ?>

    <main class="home">
        <section class="hero">
            <div>
                <h1>Trouve les mots dans la grille</h1>
                <p>Un jeu de lettres en ligne, à plusieurs.</p>
                <p><a class="button big" href="games.php">Jouer</a></p>
            </div>

            <div class="grid" aria-hidden="true">
                <?php foreach ($letters as $letter): ?>
                    <span class="tile"><?= $letter ?></span>
                <?php endforeach; ?>
            </div>
        </section>

        <section class="rules">
            <h2>Comment jouer</h2>
            <ol>
                <li>Relie des lettres voisines, diagonales comprises.</li>
                <li>N’utilise chaque case qu’une fois par mot.</li>
                <li>Marque des points avec les mots du dictionnaire.</li>
            </ol>
        </section>
    </main>

    <?php require __DIR__ . '/footer.php'; ?>
</body>
</html>
