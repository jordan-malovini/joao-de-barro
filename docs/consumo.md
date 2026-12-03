# Consumo e energia

Todos os valores de corrente são **estimativas**, a conferir com multímetro.

## Nó sensor

Acorda a cada 30 min, 5 s ligado a cerca de 120 mA; dormindo, 0,1 mA.

```
tempo acordado = 48 x 5 s = 240 s = 0,067 h
acordado       = 120 mA x 0,067 h = 8 mAh
dormindo       = 0,1 mA x 24 h    = 2,4 mAh
total          = 10,4 mAh/dia  (projeto: 15 mAh/dia)
```

Uma 18650 de 2500 mAh usando 70 %: 1750 / 15 = cerca de 116 dias sem sol. Placa de 1 W.

Com 1 mA dormindo (comum em placa pronta), o total vai a cerca de 32 mAh/dia.

## Repetidor

```
20 mA x 24 h    = 480 mAh/dia
5 dias sem sol  = 2400 mAh
com 70 % de uso = cerca de 3430 mAh
```

Duas células em paralelo e placa de 3 a 5 W em lugar aberto.
