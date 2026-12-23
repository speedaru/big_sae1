<?php
// register.php - account creation

require __DIR__ . '/db.php';
require __DIR__ . '/session.php';
require_once __DIR__ . '/functions.php';
require_once __DIR__ . '/classes/User.php';

$error = null;
$username = '';
$email = '';

if ($_SERVER['REQUEST_METHOD'] === 'POST') {
    verifyCsrf();

    $username = postString('username');
    $email = postString('email');

    try {
        if (postString('password') !== postString('passwordConfirm')) {
            throw new InvalidArgumentException('Les deux mots de passe sont différents.');
        }

        // validate fields and hash password
        $user = User::create($username, $email, postString('password'));

        $newUsername = $user->getUsername();
        $newEmail = $user->getEmail();
        $hashedPassword = $user->getPasswordHash();

        // usernames are public, we can say its taken
        $query = $pdo->prepare('SELECT 1 FROM player WHERE lower(username) = lower(:username)');
        $query->bindParam(':username', $newUsername, PDO::PARAM_STR);
        $query->execute();

        if ($query->fetch()) {
            $error = 'Ce pseudo est déjà pris.';
        }
        else {
            // add player
            $query = $pdo->prepare('INSERT INTO player (username, email, password_hash) VALUES (:username, :email, :hash)');
            $query->bindParam(':username', $newUsername, PDO::PARAM_STR);
            $query->bindParam(':email', $newEmail, PDO::PARAM_STR);
            $query->bindParam(':hash', $hashedPassword, PDO::PARAM_STR);
            $query->execute();

            header('Location: login.php?created=1');
            exit;
        }
    }
    catch (InvalidArgumentException $e) {
        $error = $e->getMessage();
    }
    catch (PDOException $e) {
        // email taken, answer like a success
        if ($e->getCode() === PG_UNIQUE_VIOLATION) {
            header('Location: login.php?created=1');
            exit;
        }

        error_log('register failed, code ' . $e->getCode());
        $error = 'Inscription impossible pour le moment.';
    }
}
?>
<!DOCTYPE html>
<html lang="fr">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>Boggle - Inscription</title>
    <link rel="stylesheet" href="style.css">
    <script src="password.js" defer></script>
</head>
<body>
    <?php require __DIR__ . '/header.php'; ?>

    <main>
        <h1>Créer un compte</h1>

        <?php if ($error !== null): ?>
            <p role="alert"><?= e($error) ?></p>
        <?php endif; ?>

        <form method="post" action="register.php">
            <input type="hidden" name="csrf" value="<?= e(csrfToken()) ?>">

            <label for="username">Pseudo</label>
            <input type="text" id="username" name="username" value="<?= e($username) ?>" required minlength="<?= User::MIN_USERNAME_LENGTH ?>" maxlength="<?= User::MAX_USERNAME_LENGTH ?>">

            <label for="email">Adresse e-mail</label>
            <input type="email" id="email" name="email" value="<?= e($email) ?>" required>

            <label for="password">Mot de passe (<?= User::MIN_PASSWORD_LENGTH ?> caractères minimum)</label>
            <input type="password" id="password" name="password" required minlength="<?= User::MIN_PASSWORD_LENGTH ?>">

            <label for="passwordConfirm">Confirmez le mot de passe</label>
            <input type="password" id="passwordConfirm" name="passwordConfirm" required minlength="<?= User::MIN_PASSWORD_LENGTH ?>">

            <button type="submit">Créer mon compte</button>
        </form>

        <p><a href="index.php">Accueil</a></p>
    </main>

    <?php require __DIR__ . '/footer.php'; ?>
</body>
</html>
