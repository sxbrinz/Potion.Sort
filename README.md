# 🧪 Potion Sort em C
 
Versão em modo texto do jogo **Potion Sort**, desenvolvida em linguagem C como trabalho prático da disciplina **Introdução à Programação (BCC201)** da **Universidade Federal de Ouro Preto (UFOP)**.
 
Um jovem alquimista misturou poções de vários tipos em diversos frascos. Sua missão é reorganizar os líquidos, transferindo-os entre os frascos, até que cada frasco fique **vazio** ou **completamente cheio com quatro unidades da mesma cor**.
 
 ##  Como compilar e executar
 
```bash
gcc potion_sort.c -o potion_sort
./potion_sort
```
 
No Windows (PowerShell ou Prompt de Comando):
 
```
gcc potion_sort.c -o potion_sort.exe
.\potion_sort.exe
```
 
##  Como jogar
 
A cada jogada, digite o frasco de **origem** e o de **destino**, separados por espaço. Por exemplo, `1 4` transfere uma unidade do topo do frasco **F1** para o frasco **F4**. Digite `0` para voltar ao menu principal (será pedida uma confirmação).
 
### Regras de movimentação
 
Um movimento só é válido quando:
 
1. Origem e destino são frascos existentes e diferentes;
2. O frasco de origem não está vazio;
3. O frasco de destino não está cheio;
4. O destino está vazio **ou** a cor no topo dele é igual à cor no topo da origem.
Cada movimento transfere **exatamente uma unidade**, retirada do topo da origem e colocada sobre o conteúdo do destino.
 
### Condição de vitória
 
Todos os frascos devem estar **vazios** ou **cheios com quatro unidades iguais**. Um frasco parcialmente preenchido não conta, mesmo que tenha uma só cor.
## 👤 Autor
 
**Sabrina Teixeira** (`@sxbrinz`)
