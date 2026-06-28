# Clasificación de texto: red neuronal clásica frente a Transformers

Proyecto de la asignatura **Procesamiento del Lenguaje Natural** del Máster en IA (VIU).

## Objetivo

Comparar dos enfoques de **clasificación automática de texto** sobre el mismo
problema: un modelo neuronal **clásico** frente a un modelo basado en
**Transformers**.

## Datos

Corpus **20 Newsgroups** (mensajes de grupos de noticias en inglés). Se trabaja con
un subconjunto de **15 categorías** y **~15 000 documentos**.

## Enfoque

- Preprocesado y **tokenización** con spaCy (`en_core_web_sm`); análisis del corpus
  (p. ej. longitud media de documentos en tokens).
- Implementación de un **clasificador neuronal clásico** (embeddings + red).
- Implementación de un **clasificador basado en Transformers**.
- **Comparativa** de ambos por métricas de clasificación, con semilla fija
  (`seed = 1337`) para reproducibilidad.

## Tecnologías

Python · TensorFlow/Keras · spaCy.

## Resultado

Comparación cuantitativa del rendimiento de ambos enfoques y análisis de sus
ventajas y limitaciones para la clasificación de texto multiclase.
