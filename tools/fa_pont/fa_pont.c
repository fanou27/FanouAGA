/*
 * fa_pont - pont USB <-> série entre la THEA1200 et la tour (Raspberry Pi Pico 2).
 * (c) 2026 ALONSO Stéphane [Fanou] - licence MIT.
 *
 * Branchée sur la THEA1200, la Pico se présente comme un port série USB (CDC-ACM) :
 * c'est le port série de l'Amiga (serial.device). Tout ce qui arrive par l'USB part
 * sur l'UART1 (broche GP4 = TX), tout ce qui arrive sur l'UART1 (GP5 = RX) repart
 * par l'USB. Côté tour, un adaptateur USB-série 3,3 V branché en croisé.
 *
 *   GP4 (TX, broche 6) ──→ RX de l'adaptateur
 *   GP5 (RX, broche 7) ←── TX de l'adaptateur
 *   GND (broche 8)     ─── GND de l'adaptateur      (PAS de 5 V ni de VCC entre les deux)
 *
 * La vitesse suit celle que demande l'Amiga (115 200 bauds pour fa_link).
 *
 * Version 1.1 - la LED donne l'état :
 *   - un petit éclair par seconde : la Pico est alimentée mais l'Amiga ne l'a pas
 *     (encore) reconnue comme port série USB ;
 *   - allumée fixe : la THEA1200 a reconnu la Pico ;
 *   - scintillement : des données passent (dans un sens ou dans l'autre).
 * Les données de la tour sont transmises dès que la Pico est reconnue, sans
 * attendre le signal DTR (certains hôtes, dont la THEA1200, ne le lèvent pas).
 */
#include "pico/stdlib.h"
#include "hardware/uart.h"
#include "hardware/irq.h"
#include "tusb.h"

#define UART_PONT uart1
#define BROCHE_TX 4
#define BROCHE_RX 5
#define VITESSE_DEFAUT 115200
#define TAILLE_ANNEAU 4096

/* données reçues de l'UART (tour), remplies sous interruption */
static volatile uint8_t anneau[TAILLE_ANNEAU];
static volatile uint32_t tete, queue;
static uint32_t activite_jusqua;

static void uart_irq(void)
{
    while (uart_is_readable(UART_PONT)) {
        uint8_t c = (uint8_t)uart_getc(UART_PONT);
        uint32_t suivant = (tete + 1) % TAILLE_ANNEAU;
        if (suivant != queue) {                /* plein : l'octet est perdu */
            anneau[tete] = c;
            tete = suivant;
        }
    }
}

static uint32_t maintenant(void) { return to_ms_since_boot(get_absolute_time()); }

static void led(void) { activite_jusqua = maintenant() + 40; }

/* état de base (éclair d'une seconde ou fixe), inversé pendant l'activité */
static void led_maj(void)
{
    uint32_t t = maintenant();
    bool base = tud_mounted() ? true : (t % 1000) < 60;
    bool actif = (int32_t)(activite_jusqua - t) > 0;
    gpio_put(PICO_DEFAULT_LED_PIN, actif ? ((t / 40) & 1) : base);
}

/* L'Amiga (ou n'importe quel hôte) change la vitesse du port : on suit. */
void tud_cdc_line_coding_cb(uint8_t itf, cdc_line_coding_t const *lc)
{
    (void)itf;
    if (lc->bit_rate >= 300 && lc->bit_rate <= 1000000)
        uart_set_baudrate(UART_PONT, lc->bit_rate);
}

int main(void)
{
    gpio_init(PICO_DEFAULT_LED_PIN);
    gpio_set_dir(PICO_DEFAULT_LED_PIN, GPIO_OUT);

    uart_init(UART_PONT, VITESSE_DEFAUT);
    gpio_set_function(BROCHE_TX, GPIO_FUNC_UART);
    gpio_set_function(BROCHE_RX, GPIO_FUNC_UART);
    uart_set_format(UART_PONT, 8, 1, UART_PARITY_NONE);
    uart_set_hw_flow(UART_PONT, false, false);
    uart_set_fifo_enabled(UART_PONT, true);
    irq_set_exclusive_handler(UART1_IRQ, uart_irq);
    irq_set_enabled(UART1_IRQ, true);
    uart_set_irq_enables(UART_PONT, true, false);

    tusb_init();

    for (;;) {
        tud_task();

        /* USB (Amiga) -> UART (tour) */
        if (tud_cdc_available()) {
            uint8_t buf[64];
            uint32_t n = tud_cdc_read(buf, sizeof buf);
            if (n) { uart_write_blocking(UART_PONT, buf, n); led(); }
        }

        /* UART (tour) -> USB (Amiga) */
        if (tete != queue && tud_mounted()) {
            uint32_t place = tud_cdc_write_available();
            while (place-- && tete != queue) {
                tud_cdc_write_char(anneau[queue]);
                queue = (queue + 1) % TAILLE_ANNEAU;
            }
            tud_cdc_write_flush();
            led();
        } else if (tete != queue) {
            queue = tete;              /* pas reconnue par l'Amiga : on jette */
            led();                     /* mais on montre que la tour parle */
        }

        led_maj();
    }
}
