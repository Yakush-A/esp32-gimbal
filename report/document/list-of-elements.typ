#import "@preview/typo-stp:0.3.0": listOfElements

#listOfElements(
  main-table-config: (
    elements: (
      (section-title: "Модули"),
      (
        code: "A1",
        name: "DC-DC преобразователь Mini560 Pro, 5 В, 5 А",
        quantity: 1,
        note: "питание сервоприводов",
      ),
      (
        code: "A2",
        name: "DC-DC преобразователь Mini360 (MP2307DN), 5 В, 1,8 А",
        quantity: 1,
        note: "питание ESP32",
      ),
      (
        code: "A3",
        name: "Зарядный модуль IP2326, USB Type-C, 2S, 8,4 В",
        quantity: 1,
        note: "заряд батареи",
      ),
      (
        code: "A4",
        name: "Модуль ESP32-DevKit (ESP32-WROOM-32)",
        quantity: 1,
        note: "контроллер",
      ),
      (
        code: "A5",
        name: "Модуль MPU6050 (GY-521)",
        quantity: 1,
        note: "датчик ориентации",
      ),

      (section-title: "Конденсаторы"),
      (
        code: "C1, C2",
        name: "Конденсатор 10 нФ, керамический",
        quantity: 2,
        note: "",
      ),
      (
        code: "C3",
        name: "Конденсатор 1000 мкФ, электролитический",
        quantity: 1,
        note: "",
      ),
      (
        code: "C4",
        name: "Конденсатор 10 нФ, керамический",
        quantity: 1,
        note: "вход АЦП",
      ),
      (
        code: "",
        name: "",
        quantity: "",
        note: "",
      ),

      (
        code: "GB1",
        name: "Батарея Li-ion 18650 2S2P, 7,4 В, 4000 мА·ч, с BMS",
        quantity: 1,
        note: "",
      ),

      (section-title: "Исполнительные механизмы"),
      (
        code: "M1",
        name: "Сервопривод MG946R",
        quantity: 1,
        note: "крен, GPIO26",
      ),
      (
        code: "M2",
        name: "Сервопривод MG946R",
        quantity: 1,
        note: "тангаж, GPIO27",
      ),

      (section-title: "Резисторы"),
      (
        code: "R1",
        name: "Резистор 100 кОм",
        quantity: 1,
        note: "верхнее плечо делителя",
      ),
      (
        code: "R2",
        name: "Резистор 33 кОм",
        quantity: 1,
        note: "нижнее плечо делителя",
      ),
      (
        code: "R3, R4",
        name: "Резистор 4,7 кОм",
        quantity: 2,
        note: "подтяжка I2C",
      ),
      (
        code: "",
        name: "",
        quantity: "",
        note: "",
      ),

      (
        code: "SA1",
        name: "Выключатель питания, 6 А",
        quantity: 1,
        note: "",
      ),
    ),
  ),
  footer-table-config: (
    doc-number: "ГУИР.6-05-0611-05.126 ПЭ3",
    title: (
      "Устройство удаленной",
      "стабилизации камеры",
    ),
    doc-type: "Перечень элементов",
    developer: "Якуш",
    reviewer: "Одинец",
    norm-control: "",
    approver: "",
    lit: "Т",
    current-page: 1,
    total-pages: 1,
    department: "ЭВМ",
    group: "450501",
  ),
)
