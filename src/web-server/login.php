<?php
// login.php - log in

require __DIR__ . '/db.php';
require __DIR__ . '/session.php';
require_once __DIR__ . '/functions.php';
require_once __DIR__ . '/lockout.php';
require_once __DIR__ . '/classes/User.php';

$error = null;
$email = '';

if ($_SERVER['REQUEST_METHOD'] === 'POST') {
    verifyCsrf();

    $email = strtolower(trim(postString('email')));
    $password = postString('password');
    $secret = $config['APP_SECRET'] ?? '';

    if (isLockedOut($pdo, $email, $secret)) {
        http_response_code(429);
        $error = 'Trop de tentatives. Réessayez dans ' . (LOCKOUT_SECONDS / 60) . ' minutes.';
    }
    else {
        // find the player
        $query = $pdo->prepare('SELECT id, username, email, password_hash FROM player WHERE lower(email) = :email');
        $query->bindParam(':email', $email, PDO::PARAM_STR);
        $query->execute();
        $row = $query->fetch();

        // check the password
        $user = null;
        if ($row) {
            $user = new User($row['username'], $row['email'], $row['password_hash'], (int) $row['id']);
        }
        else {
            password_verify($password, DUMMY_PASSWORD_HASH);
        }

        if ($user !== null && $user->verifyPassword($password)) {
            // new session id
            session_regenerate_id(true);
            $_SESSION['playerId'] = $user->getId();
            $_SESSION['username'] = $user->getUsername();

            // save login date
            $playerId = $user->getId();
            $query = $pdo->prepare('UPDATE player SET last_login_at = now() WHERE id = :id');
            $query->bindParam(':id', $playerId, PDO::PARAM_INT);
            $query->execute();

            header('Location: games.php');
            exit;
        }

        // same message for unknown email and wrong password
        recordFailure($pdo, $email, $secret);
        $error = 'Adresse e-mail ou mot de passe incorrect.';
    }
}
?>
<!DOCTYPE html>
<html lang="fr">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>Boggle - Connexion</title>
    <link rel="stylesheet" href="style.css">
    <script src="password.js" defer></script>
</head>
<body>
    <?php require __DIR__ . '/header.php'; ?>

    <main>
        <h1>Se connecter</h1>

        <?php if (isset($_GET['created'])): ?>
            <p role="status">Votre compte est prêt, vous pouvez vous connecter.</p>
        <?php endif; ?>

        <?php if (isset($_GET['reset'])): ?>
            <p role="status">Mot de passe modifié, vous pouvez vous connecter.</p>
        <?php endif; ?>

        <?php if ($error !== null): ?>
            <p role="alert"><?= e($error) ?></p>
        <?php endif; ?>

        <form method="post" action="login.php">
            <input type="hidden" name="csrf" value="<?= e(csrfToken()) ?>">

            <label for="email">Adresse e-mail</label>
            <input type="email" id="email" name="email" value="<?= e($email) ?>" required>

            <label for="password">Mot de passe</label>
            <input type="password" id="password" name="password" required>

            <button type="submit">Se connecter</button>
        </form>

        <p><a href="register.php">Créer un compte</a></p>
        <p><a href="forgot-password.php">Mot de passe oublié ?</a></p>
        <p><a href="index.php">Accueil</a></p>
    </main>

    <?php require __DIR__ . '/footer.php'; ?>
</body>
</html>
