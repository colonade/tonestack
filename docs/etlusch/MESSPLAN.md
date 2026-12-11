# Etlusch: Messplan (ersetzt die Schätzungen in etl::Est)

Was ohne Gerät geschätzt ist und wie es sich an einem Nachbau (Haible-Platine) oder an Einzelteilen messen lässt.

1. Fotowiderstände (je Stück, im Dunkeln eingewöhnt):
   - Widerstand bei mehreren Lampenspannungen 2 … 7 V (Lampe fest montiert wie auf der Platine, Abstand und Abdeckung wie gebaut): ergibt ldr_ref und ldr_gamma.
   - Dunkelwiderstand nach 10 s und nach 1 min (ldr_max), kleinster Widerstand bei 7 V (ldr_min).
   - Zeitverhalten: Lampe zwischen 3 V und 6 V springen lassen, Widerstand mit Oszilloskop über einem Teiler aufzeichnen (heller: ldr_tau_on, dunkler: ldr_tau_off).
   - Streuung der acht Stücke (ldr_spread).
2. Lampen (7 V / 100 mA): Strom bei 1 … 7 V (Kaltwiderstand, l_exp), Spannungssprung 6,5 → 7 V mit Stromaufzeichnung (l_tau); beide Lampen getrennt.
3. Trimmer: Stellungen RESO (R60), LOWLIM (R18), RANGE (R21) am gebauten Gerät ausmessen (ausgelötet oder bei abgeschalteter Versorgung).
4. Gesamtgerät:
   - LFO: Periode bei OSC. PERIOD links, Mitte, rechts (Vergleich mit 39 Hz / 0,62 Hz / 0,094 Hz).
   - Lampenspannung über dem LFO-Zyklus bei PHASING 5 und 10 (Oszilloskop an LA1 + LA2).
   - Frequenzgang L bei MANUAL, PHASING 0 / 5 / 10, FEEDBACK 0 / 10, MODULATION 5 (Lage der vier Kerben).
   - Einsatz der Selbstoszillation über FEEDBACK bei der gemessenen RESO-Stellung.
