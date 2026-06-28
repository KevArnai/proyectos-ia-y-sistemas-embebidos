# Clasificación de imágenes con redes convolucionales (CNN)

Proyecto de la asignatura **Redes Neuronales y Deep Learning** del Máster en IA (VIU).

## Objetivo

Abordar un problema de **clasificación multiclase de imágenes** (imágenes
meteorológicas) comparando dos estrategias: entrenamiento de una CNN **desde cero**
y **transfer learning**.

## Datos

*Multiclass Weather Dataset* (Kaggle). Imágenes redimensionadas a 128×128 px,
partición train/val/test, y tratamiento del **desbalanceo de clases** con
`class_weight`.

## Enfoque

- **Data augmentation** sobre el conjunto de entrenamiento (flips, rotaciones, zoom)
  para mejorar la generalización.
- **CNN desde cero:** tres bloques convolucionales (32/64/128 filtros) con
  *Batch Normalization* y *MaxPooling*, capa densa con regularización **L2** y
  **Dropout (0.4)**.
- Entrenamiento con **Adam** (lr = 3e-4), *sparse categorical crossentropy* y
  **Early Stopping** restaurando los mejores pesos.
- Comparación con un enfoque de **transfer learning**.

## Tecnologías

Python · TensorFlow/Keras.

---
*Proyecto individual de la asignatura de Redes Neuronales y Deep Learning.*
