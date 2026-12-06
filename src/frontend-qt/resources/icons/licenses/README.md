# Ícones de terceiros

`nesktop-light/` e `nesktop-dark/` contêm um subconjunto dos ícones **Breeze**
(KDE, breeze-icons 6.32), tirados de `/usr/share/icons/breeze` e
`/usr/share/icons/breeze-dark`. São usados como fallback quando o sistema não tem
os ícones necessários (GNOME, Windows...).

Única modificação: os SVG originais de 16 px foram convertidos para PNG em 16, 24,
32 e 48 px (`rsvg-convert`), sem alterar o desenho. PNG é lido pelo Qt sem plugins;
SVG exigiria o módulo Qt SVG, ausente em instalações mínimas (ex.: Windows).

- Projeto: https://invent.kde.org/frameworks/breeze-icons
- Licença: LGPL-3.0-or-later (texto em `LGPL-3.0-or-later.txt`, que complementa
  a `GPL-3.0-or-later.txt`)

Os ícones do aplicativo (`nesktop-black.png`, `nesktop-white.png`) são do autor do projeto.
