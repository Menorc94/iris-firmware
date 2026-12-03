#pragma once
// Sensore stanza AHT20 (temperatura, umidità) + BMP280 (pressione, temperatura).
// Gira nel task dell'interfaccia perché condivide il bus I2C col touch.
// Se il sensore manca, in model() restano NAN e lo schermo mostra "--".

void sensor_init();
void sensor_loop();   // da chiamare spesso: non blocca
