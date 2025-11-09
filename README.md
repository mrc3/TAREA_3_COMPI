# Traductor JSON a XML

Este es un programa en C que implementa un traductor de JSON a XML utilizando análisis sintáctico LL(1) con modo de pánico para recuperación de errores.

## Características

- Parser LL(1) con modo de pánico (sincronización por conjuntos FIRST/FOLLOW)
- Traducción durante el análisis sintáctico
- Generación de XML con indentación automática
- Manejo de todos los tipos de datos JSON:
  - Objetos anidados
  - Arrays
  - Strings (preservando comillas)
  - Números
  - Booleanos (true/false)
  - null
- Recuperación de errores con mensajes descriptivos

## Reglas de Traducción

El traductor sigue las siguientes reglas para generar el XML:

1. Para un atributo "k": `<k>valor</k>`
2. Para un array bajo un nombre "k": `<k><item>...</item>...</k>`
3. Objetos anónimos/arrays anónimos (dentro de arrays): `<item>...</item>`
4. Cadenas se imprimen con sus comillas
5. Los valores true/false/null/number se imprimen como texto simple

## Compilación

```bash
gcc -std=c11 -O2 -Wall src/translator.c -o translator
```

## Uso

```bash
./translator archivo.json > salida.xml
```

## Archivos de Prueba

El proyecto incluye dos archivos de prueba que demuestran las diferentes características del traductor:

### 1. tests/simple.json
Un ejemplo simple que muestra el manejo básico de tipos:

```json
{
    "nombre": "Juan",
    "edad": 30,
    "activo": true
}
```

Para probar:
```bash
./translator tests/simple.json > salida.xml
```

### 2. tests/fuente3.json
Un ejemplo más complejo que demuestra objetos anidados y arrays:

```json
{
    "personas": [
        {
            "ci": 1234567,
            "nombre": "Julio Perez",
            "casado": false,
            "hijos": []
        },
        {
            "ci": 7654321,
            "nombre": "Juan Gomez",
            "casado": true,
            "hijos": [
                {
                    "nombre": "Jorge",
                    "edad": 18
                },
                {
                    "nombre": "Valeria",
                    "edad": 16
                }
            ]
        }
    ]
}
```

Para probar:
```bash
./translator tests/fuente3.json > salida.xml
```

## Estructura del Código

El traductor está organizado en tres componentes principales:

1. **Analizador Léxico**
   - Implementa un scanner que reconoce tokens JSON
   - Manejo de strings con escape de caracteres
   - Soporte para números enteros y decimales
   - Reconocimiento de palabras clave (true, false, null)

2. **Analizador Sintáctico**
   - Parser LL(1) descendente recursivo
   - Implementación de modo de pánico para recuperación de errores
   - Sincronización mediante conjuntos FIRST/FOLLOW

3. **Generador XML**
   - Generación de tags XML con nombres apropiados
   - Manejo de indentación automática
   - Preservación de tipos de datos JSON en la salida XML

## Manejo de Errores

El traductor proporciona mensajes de error descriptivos que incluyen:
- Número de línea y columna donde se encontró el error
- Descripción del error encontrado
- Token esperado vs token encontrado

## Limitaciones

- Los nombres de atributos en JSON deben ser strings
- No soporta comentarios en el archivo JSON de entrada
- Tamaño máximo de strings limitado a 4095 caracteres

## Integrantes
- Marcelo Caceres, [CI/5165343]  
- [Roberto Arce], [CI/legajo]
