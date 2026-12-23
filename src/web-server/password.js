// password.js - show or hide the password fields

const SHOW_ICON = 'images/eye.svg';
const HIDE_ICON = 'images/eye-off.svg';

for (const input of document.querySelectorAll('input[type="password"]')) {
    const wrapper = document.createElement('div');
    wrapper.className = 'password-field';
    input.before(wrapper);
    wrapper.append(input);

    // "button" type so it doesnt send the form
    const button = document.createElement('button');
    button.type = 'button';

    const icon = document.createElement('img');
    icon.src = SHOW_ICON;
    icon.alt = '';
    button.append(icon);

    button.setAttribute('aria-label', 'Afficher le mot de passe');
    button.setAttribute('aria-pressed', 'false');
    wrapper.append(button);

    button.addEventListener('click', function () {
        const isHidden = input.type === 'password';
        input.type = isHidden ? 'text' : 'password';
        icon.src = isHidden ? HIDE_ICON : SHOW_ICON;
        button.setAttribute('aria-pressed', String(isHidden));
    });
}
