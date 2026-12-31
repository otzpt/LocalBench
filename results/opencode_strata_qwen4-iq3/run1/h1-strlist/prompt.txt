faz me uma lib strlist.h (so o header, vou incluir em mais do que um .c) para uma lista dinamica de strings. quero:
- `StrList l; sl_init(&l);`
- `sl_add(&l, "texto")` guarda uma copia, devolve 1 se correu bem e 0 se nao
- `sl_get(&l, i)` devolve a string ou NULL se o i nao existe
- `sl_remove(&l, i)` tira esse e mantem a ordem dos outros, devolve 1 ou 0
- `sl_find(&l, "texto")` devolve o indice ou -1
- `sl_count(&l)`
- `sl_free(&l)` liberta tudo e deixa a lista pronta a usar outra vez

nao mexas no main.c, eu escrevo esse. no fim diz me as funcoes e como as uso
