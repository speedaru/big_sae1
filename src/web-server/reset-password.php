<?php
// reset-password.php - choose a new password

require __DIR__ . '/db.php';
require __DIR__ . '/session.php';
require_once __DIR__ . '/functions.php';
require_once __DIR__ . '/classes/User.php';

// keeps the token out of the Referer header
header('Referrer-Policy: no-referrer');

$error = null;
$token = $_SERVER['REQUEST_METHOD'] === 'POST' ? postString('token') : getString('token');
$tokenHash = hash('sha256', $token);

// unused and not expired
$query = $pdo->prepare('SELECT player_id FROM password_reset WHERE token_hash = :hash AND used_at IS NULL AND expires_at > now()');
$query->execute(['hash' => $tokenHash]);
$row = $query->fetch();

if ($row && $_SERVER['REQUEST_METHOD'] === 'POST') {
    verifyCsrf();

    try {
        if (postString('password') !== postString('passwordConfirm')) {
            throw new InvalidArgumentException('Les deux mots de passe sont différents.');
        }

        $hashedPassword = User::hashPassword(postString('password'));
        $playerId = (int) $row['player_id'];

        // use the token first, so it works only once
        $query = $pdo->prepare('UPDATE password_reset SET used_at = now() WHERE token_hash = :hash AND used_at IS NULL');
        $query->execute(['hash' => $tokenHash]);

        if ($query->rowCount() === 1) {
            $query = $pdo->prepare('UPDATE player SET password_hash = :password WHERE id = :id');
            $query->bindParam(':password', $hashedPassword, PDO::PARAM_STR);
            $query->bindParam(':id', $playerId, PDO::PARAM_INT);
            $query->execute();

            header('Location: login.php?reset=1');
            exit;
        }

        $row = false;
    }
    catch (InvalidArgumentException $e) {
        $error = $e->getMessage();
    }
}
?>
<!DOCTYPE html>
<html lang="fr">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>Boggle - Nouveau mot de passe</title>
    <link rel="stylesheet" href="style.css">
    <script src="password.js" defer></script>
</head>
<body>
    <?php require __DIR__ . '/header.php'; ?>

    <main>
        <h1>Choisissez un nouveau mot de passe</h1>

        <?php if ($error !== null): ?>
            <p role="alert"><?= e($error) ?></p>
        <?php endif; ?>

        <?php if ($row): ?>
            <form method="post" action="reset-password.php">
                <input type="hidden" name="csrf" value="<?= e(csrfToken()) ?>">
                <input type="hidden" name="token" value="<?= e($token) ?>">

                <label for="password">Nouveau mot de passe (<?= User::MIN_PASSWORD_LENGTH ?> caractères minimum)</label>
                <input type="password" id="password" name="password" required minlength="<?= User::MIN_PASSWORD_LENGTH ?>">

                <label for="passwordConfirm">Confirmez le nouveau mot de passe</label>
                <input type="password" id="passwordConfirm" name="passwordConfirm" required minlength="<?= User::MIN_PASSWORD_LENGTH ?>">

                <button type="submit">Changer mon mot de passe</button>
            </form>
        <?php else: ?>
            <p role="alert">Ce lien n’est pas valide ou a expiré.</p>
            <p><a href="forgot-password.php">En demander un nouveau</a></p>
        <?php endif; ?>

        <p><a href="index.php">Accueil</a></p>
    </main>

    <?php require __DIR__ . '/footer.php'; ?>
</body>
</html>
