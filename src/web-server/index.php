<?php
// index.php - home page

require __DIR__ . '/session.php';
require_once __DIR__ . '/functions.php';
?>
<!DOCTYPE html>
<html lang="fr">
<head>
    <meta charset="UTF-8">
    <title>Boggle</title>
</head>
<body>
    <h1>Boggle</h1>

    <?php if (isset($_SESSION['playerId'])): ?>
        <p>Connecté en tant que <?= e($_SESSION['username']) ?></p>
        <form method="post" action="logout.php">
            <input type="hidden" name="csrf" value="<?= e(csrfToken()) ?>">
            <button type="submit">Se déconnecter</button>
        </form>
    <?php else: ?>
        <p><a href="login.php">Se connecter</a></p>
        <p><a href="register.php">Créer un compte</a></p>
        <p><a href="forgot-password.php">Mot de passe oublié ?</a></p>
    <?php endif; ?>
</body>
</html>
