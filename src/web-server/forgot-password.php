<?php
// forgot-password.php - ask for a reset link

require __DIR__ . '/db.php';
require __DIR__ . '/session.php';
require_once __DIR__ . '/functions.php';
require_once __DIR__ . '/mail.php';

const RESET_TOKEN_BYTES = 32;
const RESET_COOLDOWN_SECONDS = 5 * 60;

$sent = false;

if ($_SERVER['REQUEST_METHOD'] === 'POST') {
    verifyCsrf();

    $email = strtolower(trim(postString('email')));

    // find the player
    $query = $pdo->prepare('SELECT id FROM player WHERE lower(email) = :email');
    $query->bindParam(':email', $email, PDO::PARAM_STR);
    $query->execute();
    $row = $query->fetch();

    if ($row) {
        $playerId = (int) $row['id'];

        // one link every few minutes, against mail spam
        $query = $pdo->prepare('SELECT 1 FROM password_reset WHERE player_id = :id AND created_at > :since');
        $query->execute(['id' => $playerId, 'since' => date('c', time() - RESET_COOLDOWN_SECONDS)]);

        if (!$query->fetch()) {
            // cancel older links
            $query = $pdo->prepare('UPDATE password_reset SET used_at = now() WHERE player_id = :id AND used_at IS NULL');
            $query->execute(['id' => $playerId]);

            // only the hash is saved
            $token = bin2hex(random_bytes(RESET_TOKEN_BYTES));
            $query = $pdo->prepare('INSERT INTO password_reset (player_id, token_hash, expires_at) VALUES (:id, :hash, :expires)');
            $query->execute(['id' => $playerId, 'hash' => hash('sha256', $token), 'expires' => date('c', time() + RESET_LIFETIME_SECONDS)]);

            // APP_URL and not the Host header, which can be faked
            $link = ($config['APP_URL'] ?? '') . '/reset-password.php?token=' . $token;
            sendResetEmail($email, $link, $config);
        }
    }

    // same message whether the account exists or not
    $sent = true;
}
?>
<!DOCTYPE html>
<html lang="fr">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>Boggle - Mot de passe oublié</title>
    <link rel="stylesheet" href="style.css">
</head>
<body>
    <?php require __DIR__ . '/header.php'; ?>

    <main>
        <h1>Mot de passe oublié ?</h1>

        <?php if ($sent): ?>
            <p role="status">Si un compte correspond, un e-mail vient d’être envoyé.</p>
        <?php endif; ?>

        <form method="post" action="forgot-password.php">
            <input type="hidden" name="csrf" value="<?= e(csrfToken()) ?>">

            <label for="email">Adresse e-mail</label>
            <input type="email" id="email" name="email" required>

            <button type="submit">M’envoyer un lien</button>
        </form>

        <p><a href="login.php">Se connecter</a></p>
        <p><a href="index.php">Accueil</a></p>
    </main>

    <?php require __DIR__ . '/footer.php'; ?>
</body>
</html>
