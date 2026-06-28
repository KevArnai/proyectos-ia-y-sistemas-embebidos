# Generación automática de descripciones de eventos en vídeo con IA multimodal

**Trabajo Fin de Máster — Máster Universitario en Inteligencia Artificial (VIU).**
Estado: *en curso (edición 25/26)*.

## Objetivo

Desarrollar y evaluar un sistema capaz de **generar descripciones textuales breves
de eventos detectados en vídeo** mediante visión por computador y modelos
multimodales, aplicado al análisis de **partidos de fútbol amateur**.

## Datos

Dataset propio de clips y vídeos completos capturados en entorno real con un
sistema de grabación deportiva (**Veo Cam 3**). Se prepara un subconjunto de clips
**segmentados y etiquetados manualmente** para un conjunto acotado de eventos
(p. ej. gol, ocasión clara, parada, reanudación de jugada).

## Enfoque

1. **Revisión del estado del arte** en *video understanding*, detección de eventos,
   *image/video captioning* y modelos multimodales.
2. **Enfoque base (baseline):** detección/clasificación del evento + generación de
   texto mediante plantillas.
3. **Enfoque multimodal:** generación de descripciones más flexibles a partir de la
   información visual del clip.
4. **Evaluación comparativa** de ambos enfoques con métricas objetivas y análisis
   cualitativo de resultados.

## Tecnologías

Python · visión por computador · modelos multimodales · deep learning ·
procesamiento de vídeo.

## Alcance

Procesamiento *offline* sobre clips segmentados, con un conjunto reducido de
eventos para garantizar viabilidad técnica y resultados medibles.

---
*Referencia principal del estado del arte: VISTA (ACL 2025), sobre resumen
texto-vídeo.*
