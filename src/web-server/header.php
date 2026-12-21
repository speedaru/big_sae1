<?php
// header.php - top bar of every page
?>
<header>
    <a class="brand" href="index.php">Boggle en ligne</a>

    <nav>
        <?php if (isset($_SESSION['playerId'])): ?>
            <form method="post" action="logout.php">
                <input type="hidden" name="csrf" value="<?= e(csrfToken()) ?>">
                <button type="submit" class="secondary">Se déconnecter</button>
            </form>
        <?php else: ?>
            <a class="button secondary" href="forgot-password.php">Mot de passe oublié ?</a>
            <a class="button secondary" href="login.php">Se connecter</a>
            <a class="button" href="register.php">Créer un compte</a>
        <?php endif; ?>
    </nav>
</header>
