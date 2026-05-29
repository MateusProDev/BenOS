# BenOS - Sistema Operacional 64-bit com Rastro Zero e Anonimato Avançado

BenOS é um sistema operacional completo em 64 bits com interface gráfica moderna, sistema de arquivos persistente GFS, funcionalidades anti-forenses (rastro zero) e camada de anonimato avançada para proteção contra análise de tráfego e rastreamento.

## Características

- **Arquitetura**: 64-bit (long mode)
- **Bootloader**: Limine (suporte UEFI/BIOS)
- **Kernel**: C puro com mínimo de Assembly
- **Interface Gráfica**: Framebuffer nativo com biblioteca gráfica em C
- **Sistema de Arquivos**: GFS (BenOS File System) persistente
- **Rastro Zero**: Purga de RAM, cache, e disco
- **Anonimato Avançado**: Proteção contra análise de tráfego e fingerprinting
- **Stack TCP/IP**: Ethernet, ARP, IP, ICMP, TCP, UDP
- **Driver de Rede**: VirtIO-net para QEMU
- **DHCP Client**: Configuração automática de IP
- **DNS Resolver**: Resolução de nomes de domínio
- **HTTP Client**: Requisições web básicas
- **Tor Integration**: SOCKS5 para anonimato de rede
- **Teclado/Mouse**: Suporte PS/2

## Estrutura de Arquivos

```
BenOS/
├── limine.cfg          # Configuração do bootloader
├── linker.ld           # Script do linker
├── Makefile            # Sistema de build
├── disk.img            # Disco virtual 10MB
├── README.md           # Este arquivo
├── include/
│   └── benos.h         # Headers globais
└── src/
    ├── head.S          # Entry point (Assembly mínimo)
    ├── main.c          # Kernel principal
    ├── graphics.c      # Biblioteca gráfica
    ├── keyboard.c      # Driver de teclado
    ├── mouse.c         # Driver de mouse
    ├── gfs.c           # Sistema de arquivos
    ├── zerotrace.c     # Funções anti-forenses
    ├── anonymity.c     # Camada de anonimato avançado
    ├── crypto.c        # Primitivas criptográficas (ChaCha20-Poly1305)
    ├── network.c       # Stack TCP/IP
    ├── dhcp.c          # Cliente DHCP
    ├── dns.c           # DNS resolver
    ├── http.c          # HTTP client
    ├── socks5.c        # SOCKS5 client (Tor)
    ├── virtio.c        # Driver virtio-net
    ├── malloc.c        # Alocação de memória dinâmica
    ├── terminal.c      # Emulador de terminal
    ├── netconfig.c     # Configuração de rede
    └── browser.c       # Browser web simples
```

## Requisitos

Para compilar e rodar o BenOS, você precisa:

- **Linux** (recomendado) ou **WSL** no Windows
- GCC com suporte a 64-bit
- NASM (assembler)
- LD (linker)
- XORRISO (criação de ISO)
- QEMU (emulação)
- Limine bootloader

## Instalação das Ferramentas (Linux/WSL)

```bash
# Ubuntu/Debian
sudo apt update
sudo apt install gcc nasm binutils xorriso qemu-system-x86

# Baixar Limine
wget https://github.com/limine-bootloader/limine/releases/download/v5.2024.10.30/limine-5.2024.10.30-binary.zip
unzip limine-5.2024.10.30-binary.zip
mv limine-5.2024.10.30-binary limine
```

## Compilação

```bash
# Compilar kernel
make iso

# Ou passo a passo:
make clean
make iso
```

## Execução

```bash
# Rodar no QEMU com rede
make run

# Ou manualmente com rede:
qemu-system-x86_64 -cdrom benos.iso -m 512M -serial stdint -netdev user,id=net0 -device virtio-net-pci,netdev=net0

# Para testar com Tor:
# Inicie Tor em outra janela: tor
# Configure o BenOS para usar 127.0.0.1:9050 como proxy SOCKS5
```

## Uso

### Interface Visual

O BenOS possui uma interface visual profissional com:
- **Backgrounds específicos** para cada seção (menu, terminal, rede, browser)
- **Barra de status** embaixo mostrando versão, rede e anonimato
- **Suporte a mouse** com cursor visível e clique nos botões
- **Design moderno** inspirado em sistemas como Tails

### Interface Gráfica

O BenOS apresenta uma interface gráfica simples e funcional com 6 botões principais:

1. **Terminal** - Emulador de terminal com comandos de rede
2. **Navegador** - Browser web simples para acesso à internet
3. **Rede** - Configuração de rede e Tor
4. **Anonimato** - Ativa/desativa camada de anonimato avançado
5. **Rastro Zero** - Executa limpeza completa de rastros
6. **Desligar** - Desliga o sistema

### Controles

- **Teclas 1-6**: Selecionar botão
- **ENTER**: Confirmar ação
- **ESC**: Cancelar/voltar
- **Mouse**: Clique nos botões para selecionar
- **F12**: Alternar modo debug

### Sistema de Arquivos GFS

O GFS é um sistema de arquivos simples baseado em setores:
- Suporta até 16 arquivos
- Nomes de até 16 caracteres
- Armazenamento persistente em disk.img

### Rastro Zero

As funções anti-forenses incluem:
- `purge_ram()` - Zera toda a RAM
- `clear_caches()` - Limpa cache CPU (wbinvd)
- `secure_erase_disk()` - ATA Secure Erase
- `traffic_morphing()` - Ofuscação de tráfego de rede

### Rede

O BenOS possui uma stack TCP/IP completa com suporte a:
- **Ethernet**: Camada de enlace com suporte a ARP
- **IP**: Protocolo IPv4 básico
- **ICMP**: Ping e respostas
- **TCP**: Conexões confiáveis
- **UDP**: Datagramas não confiáveis
- **DHCP**: Configuração automática de IP
- **DNS**: Resolução de nomes
- **HTTP**: Cliente HTTP/1.1 básico
- **SOCKS5**: Proxy para integração com Tor

### Terminal

O terminal do BenOS oferece comandos essenciais para gerenciamento do sistema:
- `help` - Mostra comandos disponíveis
- `clear` - Limpa o terminal
- `ifconfig` - Mostra configuração de rede
- `dhcpc` - Solicita IP via DHCP
- `dns <host>` - Resolve hostname
- `anon` - Ativa/desativa anonimato
- `zero` - Executa zero trace
- `ls` - Lista arquivos
- `exit` - Sai do terminal

### Browser Web

O browser do BenOS é um cliente HTTP simples para acesso à internet:
- Digite URLs no formato `http://exemplo.com`
- Pressione ENTER para carregar a página
- Mostra o conteúdo HTML bruto da resposta
- Usa DNS para resolver hostnames
- Suporta requisições HTTP/1.1 básicas

**Nota:** O browser mostra o HTML bruto, não renderiza páginas como browsers modernos. É útil para acessar APIs e serviços simples.

### Tor Integration

O BenOS pode se conectar à rede Tor via SOCKS5:
- `tor_connect()` - Conecta ao proxy Tor
- `tor_http_get()` - Faz requisições HTTP através do Tor
- `socks5_connect()` - Conexão SOCKS5 genérica

**Nota:** Para usar Tor, inicie o daemon Tor na máquina host e configure o BenOS para usar 127.0.0.1:9050 como proxy.

### Anonimato Avançado

A camada de anonimato do BenOS implementa proteções robustas contra análise de tráfego e rastreamento:

**Proteção contra Análise de Tráfego:**
- **Padding de Pacotes**: Todos os pacotes são padronizados para tamanhos uniformes (1280-1518 bytes)
- **Ofuscação de Timing**: Delays aleatórios entre pacotes para prevenir correlação temporal
- **Reordenação de Pacotes**: Pacotes são embaralhados antes do envio
- **Tráfego Dummy**: Geração de tráfego falso para mascarar padrões reais

**Criptografia:**
- **ChaCha20-Poly1305 AEAD**: Criptografia autenticada usada em TLS 1.3 e WireGuard
- **CSPRNG**: Gerador de números aleatórios criptograficamente seguro baseado em ChaCha20
- **SHA-256**: Hash criptográfico para integridade e derivação de chaves
- **HKDF**: Derivação de chaves usando HMAC-SHA256
- **Criptografia de Memória**: Regiões sensíveis da memória são criptografadas com ChaCha20
- **Chaves Aleatórias**: Chaves criptográficas geradas com CSPRNG a cada boot

**Proteção contra Fingerprinting:**
- **Randomização de MAC**: Endereço MAC é randomizado a cada boot
- **Anti-Fingerprinting**: User agent, resolução, timezone e idioma são randomizados
- **DNS over HTTPS**: Consultas DNS são feitas sobre HTTPS para prevenir vazamento

**Kernel Hardening:**
- **KASLR**: Kernel Address Space Layout Randomization
- **Stack Canaries**: Proteção contra buffer overflow
- **W^X**: Proteção Write-XOR-Execute
- **SMEP/SMAP**: Proteção contra execução de código user-mode

**Nota Importante:**
O BenOS usa criptografia de ponta (ChaCha20-Poly1305 AEAD) que é o mesmo padrão usado em TLS 1.3 e WireGuard. Não existe sistema "perfeito" ou "impossível de ser hackeado" - estas são proteções robustas mas não absolutas. A implementação segue as melhores práticas de segurança moderna.

## Desenvolvimento

### Adicionar Novas Funcionalidades

1. Adicione funções em `src/`
2. Declare em `include/benos.h`
3. Atualize `Makefile` se necessário

### Debug

Use F12 para alternar modo debug, que mostra informações adicionais na tela.

## Troubleshooting

### Erro: "gcc: command not found"
Instale GCC: `sudo apt install gcc`

### Erro: "nasm: command not found"
Instale NASM: `sudo apt install nasm`

### Erro: "xorriso: command not found"
Instale XORRISO: `sudo apt install xorriso`

### Erro: "qemu: command not found"
Instale QEMU: `sudo apt install qemu-system-x86`

### ISO não boota
Verifique se o Limine foi baixado corretamente e se o limine.cfg está configurado.

## Licença

Este projeto é educacional. Use por sua conta e risco.

## Autor

BenOS - Sistema Operacional 64-bit com Rastro Zero