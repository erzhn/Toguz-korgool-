# Figma UI Spec: Toguz Korgool

## Concept

Интерфейс не копирует референс напрямую. Он использует его как направление: вертикальные лунки, контрастные стороны игроков, заметные коргоолы и спокойный кыргызский орнамент. Макет сделан более структурированным для защиты курсовой: сверху статус и игроки, в центре доска, снизу сообщение последнего хода.

Frame: `Desktop 1200 x 750`.

## Palette

- Background: `#242B27`.
- Header/footer: `#191F1D`.
- Board: `#7A8667`.
- Dark pit: `#5C3119`.
- Light pit: `#F0E0BE`.
- Stone: `#22BC9A`.
- Stone highlight: `#E5FFF4`.
- Accent gold: `#DEB86A`.
- Active outline: `#2EDBAE`.
- Tuz red: `#C42722`.
- Tuz blue: `#2A698E`.

## Layout

### Header

- Title `Тогуз Коргоол`: x `600`, y `28`, centered, 33 px bold.
- Black player panel: x `40`, y `24`, size `230 x 90`.
- White player panel: x `730`, y `24`, size `230 x 90`.
- Status panel: x `330`, y `68`, size `540 x 48`.
- Buttons:
  - `Новая игра`: x `980`, y `28`, size `160 x 42`;
  - `Выход`: x `980`, y `78`, size `160 x 42`.

### Board

- Board container: x `52`, y `156`, size `1096 x 466`.
- Top row label: `КАРА / ЧЕРНЫЕ`.
- Bottom row label: `АК / БЕЛЫЕ`.
- Middle separator line across board center.

### Pits

Pit component:

- Rectangle/cell size: `102 x 150`.
- Inner well: x + 13, y + 43, width `76`, height `93`.
- Count text: top of cell, 28 px bold.
- Stones: teal circles arranged in 2 or 3 columns.
- Active state: turquoise outline.
- Tuz state: red or blue fill with `ТУЗ` label.

Bottom row centers:

`118, 238, 358, 478, 598, 718, 838, 958, 1078` at y `515`.

Top row centers:

same x positions at y `263`, visually numbered left to right `9..1`.

### Kazans

- Black kazan: x `86`, y `348`, size `270 x 78`.
- White kazan: x `844`, y `348`, size `270 x 78`.
- Large score in center.

### Last Move

- Panel: x `80`, y `670`, size `1040 x 54`.
- Header: `Последний ход`.
- Message: last move text from `MoveResult`.

## Components

- `Pit / Лунка`
- `KorgoolStone / Коргоол`
- `Kazan / Казан`
- `PlayerPanel / Панель игрока`
- `StatusPanel / Панель статуса`
- `Button / Кнопка`
- `LastMovePanel / Последний ход`
- `OrnamentBand / Орнаментальная полоса`
