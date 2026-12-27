> **Edition:** Cascade Edition 1.0.0 — controlled research-documentation edition.

# K3: 25 расширенных теоретических моделей

> **Cascade Edition 1.0.0** — редакция научного документа; отметка не изменяет доказательный статус утверждений.

**Каталог:** `K3-ETM-25` · **Редакция:** 0.2.0 · **Статус:** исследовательские спецификации

## Каноническая база

\[B=1000,\quad a_i\in\{0,\ldots,999\},\quad i=0\text{ — младшая позиция},\]
\[\operatorname{Val}_{K3}(a)=\sum_{i=0}^{m}a_iB^i.\]

`k` остаётся лексическим разделителем. Нулевые группы сохраняют позиционный смысл.

## Классификация

`formalizable_with_redefinition` — требуется новая точная постановка; `corrected_core` — классическое ядро после сужения; `rejected_as_stated` — отклонена исходная формулировка, не вся математическая область.

| ID | Model | Classification |
|---|---|---|
| K3-FD | Фрактальная размерность каскада | formalizable_with_redefinition |
| K3-TS | Топология разделительных связей | formalizable_with_redefinition |
| K3-DC | Кривизна дискретного потока | formalizable_with_redefinition |
| K3-MCF | Многообразие канонических форм | formalizable_with_redefinition |
| K3-KT | Теория узлов переноса | formalizable_with_redefinition |
| K3-OM | Оптическая метрика преломления | formalizable_with_redefinition |
| K3-HA | Аберрация высоких частот | rejected_as_stated |
| K3-GF | Гравитационное поле значений | formalizable_with_redefinition |
| K3-CD | Хроматическая декомпозиция | formalizable_with_redefinition |
| K3-SZ | Сингулярность нулевой группы | rejected_as_stated |
| K3-ED | Энтропийный распад каскада | formalizable_with_redefinition |
| K3-NA | Аттракторы нормализации | corrected_core |
| K3-CC | Хаос в цепях переноса | formalizable_with_redefinition |
| K3-BR | Резонанс основания | rejected_as_stated |
| K3-QF | Квантование потока данных | rejected_as_stated |
| K3-MT | Кольцо модулярных теней | corrected_core |
| K3-SS | Спинорное представление знака | rejected_as_stated |
| K3-LP | Алгебра перестановок групп | corrected_core |
| K3-HE | Гомотопия эквивалентных записей | formalizable_with_redefinition |
| K3-CS | Категориальная семантика K3 | corrected_core |
| K3-TH | Термодинамика вычислений | rejected_as_stated |
| K3-ID | Информационная плотность группы | corrected_core |
| K3-CP | Когерентность параллельных потоков | formalizable_with_redefinition |
| K3-ZT | Туннелирование через нули | rejected_as_stated |
| K3-HP | Голографический принцип K3 | rejected_as_stated |

## K3-FD · Фрактальная размерность каскада

**Proof:** `not_proved` · **Implementation:** `not_implemented` · **Independent review:** `not_reviewed`

**Definition:** Конечное множество точек имеет dim_H=0; конечная полилиния — dim_H=1 при невырожденном сегменте. Нетривиальная фрактальная размерность требует явно заданного предельного объекта.

**Formula:** dim_H(G)=0 для конечного G; dim_B(F)=lim log Nε(F)/log(1/ε) при существовании предела.

**Carrier:** Конечный профиль и граф {(i,aᵢ)}⊂ℝ²; отдельно — бесконечный предел/IFS.

**Typed signature:** `dim_H:P(ℝ²)\{∅}→[0,2]; dim_B defined only where its limit exists`

**Well-definedness:** Фиксировать евклидову метрику; конечное непустое множество имеет dim_H=0.

**Boundary:** L~B^(Df·δ) не следует из позиционной записи; box-counting не доказывает Hausdorff dimension.

**Classical crosswalk:** Фрактальная геометрия; Hausdorff/Minkowski dimension; IFS.

**Assumptions:** Заданы метрика и отображение.; Для IFS заданы сжатия.

**Proof obligations:** Задать носитель и предел.; Доказать существование аттрактора.; Различить виды размерности.

**Next obligation:** Задать IFS/предел и доказать закон масштабирования.

**Finite fixture:** dim_H(G)=0

---

## K3-TS · Топология разделительных связей

**Proof:** `not_proved` · **Implementation:** `not_implemented` · **Independent review:** `not_reviewed`

**Definition:** k остаётся разделителем; топологический объект задаётся отдельным правилом, гомология относится к нему.

**Formula:** Для графа β₁=|E|−|V|+c=dim H₁(K;𝔽).

**Carrier:** Конечный граф/комплекс K(a) с явно заданными вершинами и рёбрами.

**Typed signature:** `β₁:FinGraph→ℕ₀; β₁(G)=|E|−|V|+c(G); complex case dim H₁(K;𝔽)`

**Well-definedness:** Для графа c(G) — число компонент; для комплекса заданы цепные группы и граничные операторы.

**Boundary:** Нулевой пробег на пути не создаёт цикл; ноль коэффициента не есть гомологическая дыра.

**Classical crosswalk:** Теория графов и симплициальная гомология.

**Assumptions:** Носитель конечен.; Поле и смежность заданы.

**Proof obligations:** Построить K(a).; Задать границы и поле.; Доказать корректность конструкции.

**Next obligation:** Определить каноническое отображение профиля в комплекс.

**Finite fixture:** β₁=0

---

## K3-DC · Кривизна дискретного потока

**Proof:** `not_proved` · **Implementation:** `not_implemented` · **Independent review:** `not_reviewed`

**Definition:** Кривизна тройки соседних точек — обратный радиус описанной окружности; коллинеарный предел задаётся нулём.

**Formula:** κᵢ=4Aᵢ/(|pᵢ−pᵢ₋₁||pᵢ₊₁−pᵢ||pᵢ₊₁−pᵢ₋₁|); C=Σκᵢℓᵢ.

**Carrier:** Точки pᵢ=(i,aᵢ) в евклидовой плоскости.

**Typed signature:** `κ:NondegenerateTriangle→ℝ₊; κ=4A/(ℓ₁ℓ₂ℓ₃)`

**Well-definedness:** Стороны положительны и A>0; коллинеарный предел обрабатывается отдельно.

**Boundary:** Не является стоимостью процессора без отдельной модели и бенчмарков.

**Classical crosswalk:** Дискретная дифференциальная геометрия.

**Assumptions:** Единая метрика.; Границы и вырожденные тройки обработаны.

**Proof obligations:** Проверить размерности.; Обработать вырождения.; Latency измерять отдельно.

**Next obligation:** Зафиксировать единицы осей, края и веса интегральной кривизны.

**Finite fixture:** A=0 ⇒ κ=0

---

## K3-MCF · Многообразие канонических форм

**Proof:** `not_proved` · **Implementation:** `not_implemented` · **Independent review:** `not_reviewed`

**Definition:** Cₙ — конечное дискретное метрическое пространство; риманова структура требует дополнительного гладкого носителя.

**Formula:** d_H(a,b)=Σ1[aᵢ≠bᵢ]; dΦ=||Φ(a)−Φ(b)||₂ при инъективном Φ.

**Carrier:** Конечное множество профилей Cₙ и отображение Φ:Cₙ→ℝᵈ.

**Typed signature:** `d_H:Cₙ×Cₙ→ℕ₀; d_Φ(a,b)=||Φ(a)−Φ(b)||₂ only for injective Φ`

**Well-definedness:** d_H — метрика; d_Φ — метрика только при инъективности Φ.

**Boundary:** Конечный набор сам по себе не даёт многообразия положительной размерности.

**Classical crosswalk:** Метрические пространства и риманова геометрия.

**Assumptions:** Длина фиксирована.; Φ инъективно.; Для римановой версии заданы manifold и g>0.

**Proof obligations:** Доказать аксиомы метрики.; Проверить инъективность.; Обосновать гладкую структуру.

**Next obligation:** Построить инъективное embedding; риманову версию отделить.

**Finite fixture:** d_H=1

---

## K3-KT · Теория узлов переноса

**Proof:** `not_proved` · **Implementation:** `not_implemented` · **Independent review:** `not_reviewed`

**Definition:** Узловой инвариант применим после задания стренд, перекрёстков, ориентации и closure.

**Formula:** J(L)∈ℤ[t±1/2], L=Closure(Braid(trace)).

**Carrier:** Трасса переносов, явно отображённая в ориентированное замкнутое зацепление/косу.

**Typed signature:** `J:OrientedLink→ℤ[t^{±1/2}]; T:CarryTrace⇀OrientedLink`

**Well-definedness:** Диаграмма, ориентация и closure заданы; нужна инвариантность по движениям Рейдемейстера.

**Boundary:** Полином Джонса не применяется к произвольному списку переносов и не измеряет CPU cost.

**Classical crosswalk:** Теория узлов/кос; движения Рейдемейстера.

**Assumptions:** Отображение событий в диаграмму задано.; Ориентация и closure заданы.; Инвариантность доказана.

**Proof obligations:** Определить trace→link.; Проверить инвариантность.; Cost исследовать отдельно.

**Next obligation:** Определить carry-trace→oriented-link и доказать корректность.

**Finite fixture:** Jones polynomial undefined

---

## K3-OM · Оптическая метрика преломления

**Proof:** `not_proved` · **Implementation:** `not_implemented` · **Independent review:** `not_reviewed`

**Definition:** Линза — оператор признаков или взвешенная метрика; исходное значение K3 остаётся неизменным.

**Formula:** Lη(a)ᵢ=ηᵢaᵢ; dη(a,b)=||Lη(a)−Lη(b)||₂.

**Carrier:** Профиль a∈{0,…,999}ⁿ и веса ηᵢ>0.

**Typed signature:** `L_η:ℝⁿ→ℝⁿ, L_η=diag(η); η∈(0,∞)ⁿ`

**Well-definedness:** Положительные конечные веса делают диагональный оператор обратимым; Val_K3 не сохраняется автоматически.

**Boundary:** В общем случае ValK3(Lη(a))≠ValK3(a).

**Classical crosswalk:** Взвешенные нормы и диагональные операторы.

**Assumptions:** ηᵢ конечны и >0.; i=0 — младшая группа.; Линза действует на признаки, не на каноническое слово.

**Proof obligations:** Доказать обратимость.; Отдельно доказать сохранение Val, если заявлено.; Указать численную точность.

**Next obligation:** Выбрать цель линзования и доказать любые дополнительные инварианты.

**Finite fixture:** Lη(a)=[6,4]

---

## K3-HA · Аберрация высоких частот

**Proof:** `not_proved` · **Implementation:** `not_implemented` · **Independent review:** `not_reviewed`

**Definition:** Соседний перепад — амплитудный контраст, не определение высокой частоты; поправка должна относиться к конкретному квантователю.

**Formula:** TV(a)=Σ|aᵢ₊₁−aᵢ|; nearest-level Qh: |x−Qh(x)|≤h/2.

**Carrier:** Конечный сигнал с отдельным DFT/квантователем.

**Typed signature:** `DFTₙ:𝕂ⁿ→𝕂ⁿ; Q_h:ℝ→hℤ; e_h=x−Q_h(x)`

**Well-definedness:** Фиксируются sampling, DFT normalization и границы; nearest rounding даёт |e_h|≤h/2.

**Boundary:** В точной целочисленной арифметике нет неизбежной ошибки округления; Δaberr без Q не определён.

**Classical crosswalk:** DFT, total variation, теория квантования.

**Assumptions:** Частотная сетка и границы заданы.; Квантователь и шаг h объявлены.

**Proof obligations:** Задать спектральный оператор.; Доказать границу ошибки.; Не выводить частоту из одного скачка.

**Next obligation:** Задать компрессор и доказать границу ошибки.

**Finite fixture:** TV=10; нужен DFT

---

## K3-GF · Гравитационное поле значений

**Proof:** `not_proved` · **Implementation:** `not_implemented` · **Independent review:** `not_reviewed`

**Definition:** Дискретный потенциал — математическая аналогия, не физическое поле K3; latency-регрессия исследуется отдельно.

**Formula:** Uᵢ=−GΣⱼ≠ᵢmⱼ/|i−j|ᵅ.

**Carrier:** Позиции i, массы mᵢ=φ(aᵢ)≥0, G≥0, α>0.

**Typed signature:** `U:I→ℝ, U(i)=−GΣ_{j≠i}m_j/|i−j|^α`

**Well-definedness:** I конечно, позиции различны; сумма потенциала конечна.

**Boundary:** Потенциал не притягивает коэффициенты и не замедляет процессор сам по себе.

**Classical crosswalk:** Дискретные потенциалы и графовые ядра.

**Assumptions:** φ≥0; позиции различны/регуляризованы.

**Proof obligations:** Проверить конечность суммы.; Для latency контролировать confounders.; Воспроизвести эксперимент.

**Next obligation:** Задать φ и отдельный измерительный протокол для latency.

**Finite fixture:** U₀=−2G

---

## K3-CD · Хроматическая декомпозиция

**Proof:** `not_proved` · **Implementation:** `not_implemented` · **Independent review:** `not_reviewed`

**Definition:** RGB — условные имена компонент; позиционные маски не означают спектр света.

**Formula:** Fr+Fg+Fb=I; для проекторов Fj²=Fj, FiFj=0.

**Carrier:** Векторное пространство профилей и три линейных канала.

**Typed signature:** `Pᵣ,Pg,Pb∈End(V); Pⱼ²=Pⱼ; PᵢPⱼ=0; ΣPⱼ=I`

**Well-definedness:** Проекторные тождества и Pᵣ+Pg+Pb=I выполняются на всём V.

**Boundary:** Разложение признаков не является оптическим явлением или новым синтаксисом K3.

**Classical crosswalk:** Прямые суммы и линейные проекторы.

**Assumptions:** Носитель и поле заданы.

**Proof obligations:** Проверить сумму операторов.; Доказать свойства проекторов.; Проверить реконструкцию.

**Next obligation:** Построить проекторы из признаков K3 и доказать реконструкцию.

**Finite fixture:** Pr+Pg+Pb=I

---

## K3-SZ · Сингулярность нулевой группы

**Proof:** `not_proved` · **Implementation:** `not_implemented` · **Independent review:** `not_reviewed`

**Definition:** Нулевой коэффициент сохраняет позицию; потеря данных возникает при отдельном неинъективном erasure.

**Formula:** E_S:Aⁿ→(A∪{⊥})ⁿ; E_S(a)ᵢ=⊥ for i∈S; ⊥≠0.

**Carrier:** Профиль K3 и отдельный оператор стирания с маркером ⊥.

**Typed signature:** `E_S:Aⁿ→(A⊔{⊥})ⁿ; E_S(a)ᵢ=⊥ iff i∈S`

**Well-definedness:** S⊆{0,…,n−1}; ⊥ не принадлежит алфавиту коэффициентов.

**Boundary:** У нулевой группы нет горизонта событий; она не стирает переносы.

**Classical crosswalk:** Стирающие каналы и кодирование с потерями.

**Assumptions:** S задано.; ⊥ вне алфавита.; Критерий восстановления указан.

**Proof obligations:** Описать волокна E_S.; Доказать неинъективность.; Отделить erasure от отсутствия данных.

**Next obligation:** Задать recovery и side-information контракт.

**Finite fixture:** Val=2000001; ⊥≠0

---

## K3-ED · Энтропийный распад каскада

**Proof:** `not_proved` · **Implementation:** `not_implemented` · **Independent review:** `not_reviewed`

**Definition:** Потерю информации измеряют взаимной информацией; для марковского канала действует data processing.

**Formula:** A→Yt→Yt+1 ⇒ I(A;Yt+1)≤I(A;Yt).

**Carrier:** Случайная величина A и цепочка каналов A→Y₀→Y₁…

**Typed signature:** `A→Y_t→Y_{t+1}; I(A;Y_{t+1})≤I(A;Y_t) under Markov condition`

**Well-definedness:** Совместный закон задан и выполнена марковская факторизация A→Y_t→Y_{t+1}.

**Boundary:** H(Yt) не обязана убывать; универсальный log(SNR)-закон не следует.

**Classical crosswalk:** Теория информации и марковские каналы.

**Assumptions:** Совместный закон и каналы заданы.

**Proof obligations:** Задать вероятностную модель.; Доказать марковское условие.; Вывести закон скорости отдельно.

**Next obligation:** Задать распределение, канал шума и SNR-модель.

**Finite fixture:** I(A;Y₂)≤I(A;Y₁)

---

## K3-NA · Аттракторы нормализации

**Proof:** `not_proved` · **Implementation:** `not_implemented` · **Independent review:** `not_reviewed`

**Definition:** Канонизация Π сохраняет оценку и фиксирует канонические формы; при единственной нормальной форме идемпотентна.

**Formula:** Val(Π(a))=Val(a); Π(c)=c; Π²=Π.

**Carrier:** Сырые целочисленные профили и канонические представители.

**Typed signature:** `Π:RawK3Profile⇀CanonicalK3Profile; Π²=Π after normal-form proof`

**Well-definedness:** Входной класс определён; сохранение значения, termination и уникальность формы доказаны.

**Boundary:** Нормализаций/канонических чисел бесконечно много; нет конечного набора глобальных аттракторов.

**Classical crosswalk:** Нормальные формы и редукционные системы.

**Assumptions:** Алгоритм определён.

**Proof obligations:** Доказать сохранение значения.; Доказать завершимость/конфлюэнтность.; Доказать единственность формы.

**Next obligation:** Доказать termination/confluence для точного входного класса.

**Finite fixture:** Π(raw)=[0,1]; Π²=Π

---

## K3-CC · Хаос в цепях переноса

**Proof:** `not_proved` · **Implementation:** `not_implemented` · **Independent review:** `not_reviewed`

**Definition:** Для двух операндов sᵢ=aᵢ+bᵢ+cᵢ, rᵢ=sᵢ mod B, cᵢ₊₁=floor(sᵢ/B).

**Formula:** c₀=0; sᵢ=aᵢ+bᵢ+cᵢ; rᵢ=sᵢ mod1000; cᵢ₊₁=floor(sᵢ/1000).

**Carrier:** Переносы при сложении двух канонических профилей.

**Typed signature:** `Add_K3:Cₙ×Cₙ→C_{n+1}; sᵢ=aᵢ+bᵢ+cᵢ; rᵢ=sᵢ mod 1000`

**Well-definedness:** c₀=0; операнды конечны и каноничны; последний перенос сохраняется.

**Boundary:** Длинный carry не является хаосом без пространства состояний, метрики и критерия.

**Classical crosswalk:** Позиционная арифметика и автоматы переноса.

**Assumptions:** Два неотрицательных канонических операнда; обход LSD→MSD.

**Proof obligations:** Доказать баланс.; Оценить длину цепи.; Для хаоса задать строгий критерий.

**Next obligation:** Доказать баланс, carry bounds и знаковую семантику.

**Finite fixture:** carry=[1,1,1,1]

---

## K3-BR · Резонанс основания

**Proof:** `not_proved` · **Implementation:** `not_implemented` · **Independent review:** `not_reviewed`

**Definition:** Периодичность можно изучать спектрально; резонанс требует модели возбуждения и отклика.

**Formula:** X(ω)=Σᵢ(aᵢ−ā)e^(−2πiωi/n).

**Carrier:** Центрированный сигнал и DFT/автокорреляция.

**Typed signature:** `DFTₙ:ℝⁿ→ℂⁿ; H(ω)=declared system response`

**Well-definedness:** Заданы дискретизация, окно, нормировка, границы и передаточная функция.

**Boundary:** Основание 1000 — позиционный параметр, не собственная физическая частота.

**Classical crosswalk:** DFT и теория линейных систем.

**Assumptions:** Частотная сетка и границы заданы.

**Proof obligations:** Задать нулевую гипотезу.; Построить динамику отклика.

**Next obligation:** Задать возбуждение, демпфирование, отклик и критерий резонанса.

**Finite fixture:** Пик DFT ≠ доказательство resonance

---

## K3-QF · Квантование потока данных

**Proof:** `not_proved` · **Implementation:** `not_implemented` · **Independent review:** `not_reviewed`

**Definition:** Коэффициенты дискретны; единичная поправка в позиции i меняет значение на Bᶦ. Это не физические кванты и не запрет непрерывных приближений.

**Formula:** ΔValᵢ=Bᶦ=1000ᶦ; log₂(1000)≈9.965784 bits.

**Carrier:** Коэффициенты K3 и позиционные веса Bᶦ; отдельно — квантователь аппроксимации.

**Typed signature:** `Δᵢ:ℤⁿ→ℤ; Δᵢ(a)=Val(a+eᵢ)−Val(a)=1000ⁱ`

**Well-definedness:** Val(a)=Σaᵢ·1000ⁱ; позиционное приращение вычисляется точно.

**Boundary:** Непрерывные приближения допустимы при явной погрешности.

**Classical crosswalk:** Позиционные системы, квантование и теория информации.

**Assumptions:** Позиция задана; коэффициент отличён от целого; квантователь задан отдельно.

**Proof obligations:** Вывести позиционный вес.; Разделить точную и приближённую модели.

**Next obligation:** Сформулировать отдельную физическую/информационную задачу квантования.

**Finite fixture:** ΔVal=1000000

---

## K3-MT · Кольцо модулярных теней

**Proof:** `not_proved` · **Implementation:** `not_implemented` · **Independent review:** `not_reviewed`

**Definition:** Тень младших n групп есть класс вычета по модулю Bⁿ; это фактор-кольцо, не поле.

**Formula:** πn(x)=x mod Bⁿ; kerπn=Bⁿℤ.

**Carrier:** Кольцо ℤ и фактор-кольцо ℤ/Bⁿℤ, n≥1.

**Typed signature:** `πₙ:ℤ→ℤ/(1000ⁿℤ); πₙ(x)=[x]_{1000ⁿ}`

**Well-definedness:** Модуль положителен; фактор-кольцо имеет делители нуля и не является полем.

**Boundary:** ℤ/1000ⁿℤ имеет делители нуля и не является полем.

**Classical crosswalk:** Фактор-кольца, идеалы, CRT, 1000-адические числа.

**Assumptions:** n≥1; модуль фиксирован.

**Proof obligations:** Доказать гомоморфизм и ядро.; Проверить совместимость уровней.; Для предела задать топологию.

**Next obligation:** Доказать совместимость обратной системы и inverse-limit утверждение.

**Finite fixture:** π₂(x)=567234

---

## K3-SS · Спинорное представление знака

**Proof:** `not_proved` · **Implementation:** `not_implemented` · **Independent review:** `not_reviewed`

**Definition:** Знак — скаляр −1,0,+1; спинор требует Spin(d), модуля и заданного действия.

**Formula:** sgn:ℤ→{−1,0,+1}; ρ:Spin(d)→GL(S).

**Carrier:** ℤ со знаком; отдельно фаза U(1) и возможное Spin(d)-представление.

**Typed signature:** `sgn:ℤ→{−1,0,+1}; spinor action ρ:Spin(d)→GL(S) requires separate definition`

**Well-definedness:** Знак отделён от фазы; Spin(d), модуль и действие нужны отдельно.

**Boundary:** Фаза U(1) не является спинором; знак не порождает Spin(d) автоматически.

**Classical crosswalk:** Функция знака и теория представлений Spin-групп.

**Assumptions:** Ноль выделен; фаза самостоятельна; spin action задан.

**Proof obligations:** Сохранить функцию знака.; Определить фазовое действие.; Задать спинорный модуль.

**Next obligation:** Задать Spin(d)-геометрию, модуль и групповое действие.

**Finite fixture:** sgn(x)=−1,0,+1

---

## K3-LP · Алгебра перестановок групп

**Proof:** `not_proved` · **Implementation:** `not_implemented` · **Independent review:** `not_reviewed`

**Definition:** Перестановки образуют Sₙ и порождаются транспозициями; конечная дискретная группа Ли имеет нулевую алгебру Ли.

**Formula:** σ·a=(aσ⁻¹(0),…); Sₙ=⟨(ij)⟩.

**Carrier:** Вектор длины n и действие симметрической группы Sₙ на индексах.

**Typed signature:** `act:Sₙ×Aⁿ→Aⁿ; (σ·a)ᵢ=a_{σ⁻¹(i)}`

**Well-definedness:** Обратная индексация задаёт групповое действие; перестановки обычно меняют K3-значение.

**Boundary:** Перестановка позиций обычно меняет значение K3; swap не есть нетривиальная алгебра Ли.

**Classical crosswalk:** Симметрические группы и групповые алгебры.

**Assumptions:** n фиксировано; действие на позициях.

**Proof obligations:** Проверить групповое действие.; Задать поле групповой алгебры.; Исследовать орбиты.

**Next obligation:** Определить подгруппу, сохраняющую нужную структуру K3.

**Finite fixture:** |S₃|=6

---

## K3-HE · Гомотопия эквивалентных записей

**Proof:** `not_proved` · **Implementation:** `not_implemented` · **Independent review:** `not_reviewed`

**Definition:** Перенос кратного B из i в i+1 задаёт ребро графа и сохраняет оценку; конечный путь задаёт достижимость, не непрерывную гомотопию.

**Formula:** cᵢ'=cᵢ−Bq; cᵢ₊₁'=cᵢ₊₁+q; Σcᵢ'Bᶦ=ΣcᵢBᶦ.

**Carrier:** Граф переписываний конечных профилей, соединённых переносами.

**Typed signature:** `→⊆ℤ⁽ᴺ⁾×ℤ⁽ᴺ⁾; ≡ is equivalence closure of declared rewrite moves`

**Well-definedness:** Ходы имеют конечный носитель; directed normalization отделена от equivalence.

**Boundary:** Гомотопия требует топологической реализации; единственная форма требует завершимости/конфлюэнтности.

**Classical crosswalk:** Переписывающие системы и конфлюэнтность.

**Assumptions:** Профиль конечен; q∈ℤ; rewrite rules заданы.

**Proof obligations:** Доказать инвариант переноса.; Доказать termination/confluence.; Для homotopy задать топологию.

**Next obligation:** Доказать termination/confluence и задать топологическую реализацию.

**Finite fixture:** −3000+3·1000=0

---

## K3-CS · Категориальная семантика K3

**Proof:** `not_proved` · **Implementation:** `not_implemented` · **Independent review:** `not_reviewed`

**Definition:** Категория задаётся Ob, Hom, композицией и тождествами; функтор требует целевой категории и законов.

**Formula:** F(g∘f)=F(g)∘F(f); F(idX)=idF(X).

**Carrier:** Категория типизированных объектов и морфизмов K3.

**Typed signature:** `F:C_K3→C_M; F(g∘f)=F(g)∘F(f); F(id)=id`

**Well-definedness:** Объекты, Hom, композиция, тождества и целевая категория определены.

**Boundary:** Метафора без Hom/композиции/тождеств не категория; не означает backend.

**Classical crosswalk:** Теория категорий и функторы.

**Assumptions:** Типы объектов/морфизмов заданы; композиция ассоциативна.

**Proof obligations:** Определить Ob/Hom.; Доказать законы категории.; Доказать функториальность.

**Next obligation:** Построить обе категории и функтор на морфизмах.

**Finite fixture:** F(gf)=F(g)F(f); F(id)=id

---

## K3-TH · Термодинамика вычислений

**Proof:** `not_proved` · **Implementation:** `not_implemented` · **Independent review:** `not_reviewed`

**Definition:** Ландауэр ограничивает диссипацию при логически необратимом стирании; переносы не равны стёртым битам без физической модели.

**Formula:** Q≥Nerase·kBT ln2 в идеализированной изотермической постановке.

**Carrier:** Физическая реализация вычисления в памяти при температуре T.

**Typed signature:** `Q_min(N_erase,T)=N_erase·k_B·T·ln2 under Landauer assumptions`

**Well-definedness:** Устройство, протокол физического стирания, температура и число стертых бит заданы.

**Boundary:** Переносы не выделяют фиксированное тепло; энтропия не обязана расти при каждом переносе.

**Classical crosswalk:** Принцип Ландауэра и термодинамика информации.

**Assumptions:** Заданы устройство и температура; определены стираемые биты.

**Proof obligations:** Описать физическую память.; Определить Nerase.; Указать протокол и границы.

**Next obligation:** Связать операцию K3 с физическим стиранием.

**Finite fixture:** Qmin=8·kB·T·ln2

---

## K3-ID · Информационная плотность группы

**Proof:** `not_proved` · **Implementation:** `not_implemented` · **Independent review:** `not_reviewed`

**Definition:** Информация группы зависит от распределения; зависимые позиции требуют условной/совместной энтропии.

**Formula:** H(Aᵢ)=−Σpᵢlog₂pᵢ≤log₂(1000)≈9.965784 bits.

**Carrier:** Случайная величина Aᵢ∈{0,…,999} с законом pᵢ.

**Typed signature:** `H:Δ({0,…,999})→[0,log₂(1000)]; H(p)=−Σp(x)log₂p(x)`

**Well-definedness:** p нормировано; 0log₂0=0; зависимость учитывается условной энтропией.

**Boundary:** Одна группа не несёт фиксированное число бит; сумма marginal entropy равна joint только при независимости.

**Classical crosswalk:** Энтропия Шеннона и условная энтропия.

**Assumptions:** pᵢ нормировано; закон/датасет задан; log base указан.

**Proof obligations:** Оценить pᵢ и неопределённость.; Различить entropy/code length/storage.

**Next obligation:** Задать датасет, оцениватель и статистическую неопределённость.

**Finite fixture:** H=log₂(1000)≈9.9657842847

---

## K3-CP · Когерентность параллельных потоков

**Proof:** `not_proved` · **Implementation:** `not_implemented` · **Independent review:** `not_reviewed`

**Definition:** Когерентность — равенство результата параллельного расписания последовательной семантике и отсутствие гонок; это не quantum decoherence.

**Formula:** G=(V,E) DAG; every valid σ: Resultσ(x)=Resultseq(x).

**Carrier:** DAG задач, зависимости переносов и допустимые параллельные расписания.

**Typed signature:** `For every valid schedule σ: Result_σ(x)=Result_seq(x) on a declared DAG`

**Well-definedness:** DAG ацикличен; конфликтующие read/write операции контролируются.

**Boundary:** Синхронизационная ошибка не является квантовой декогеренцией.

**Classical crosswalk:** Параллельные алгоритмы, DAG scheduling, сериализуемость.

**Assumptions:** DAG ацикличен; read/write sets заданы; точная семантика фиксирована.

**Proof obligations:** Построить DAG.; Проверить interleavings или доказать сериализуемость.; Фиксировать редукции.

**Next obligation:** Определить memory model и доказать корректность всех расписаний.

**Finite fixture:** schedule respects dependency

---

## K3-ZT · Туннелирование через нули

**Proof:** `not_proved` · **Implementation:** `not_implemented` · **Independent review:** `not_reviewed`

**Definition:** Ноль — позиционное значение; обратимое RLE хранит значение и длину серии. Удаление нулей без смещений теряет данные.

**Formula:** RLE(a)=((v₁,ℓ₁),…); Σℓⱼ=n; Decode(RLE(a))=a.

**Carrier:** Профиль и обратимое run-length encoding, включая нулевые серии.

**Typed signature:** `RLE:A*→(A×ℕ₊)*; Decode∘RLE=id`

**Well-definedness:** Длины серий положительны, сумма длин равна длине слова, декодирование однозначно.

**Boundary:** Нет туннелирования без вероятностной модели; сохранение следует из декодирования.

**Classical crosswalk:** Run-length encoding и позиционная арифметика.

**Assumptions:** Длины положительны; сумма равна n; формат однозначен.

**Proof obligations:** Доказать Decode∘RLE=id.; Оценить стоимость хранения.; Показать потерю при удалении нулей.

**Next obligation:** Определить сериализованный формат и round-trip/стоимость.

**Finite fixture:** RLE=[(1,1),(0,3),(4,1)]; Decode(RLE)=a

---

## K3-HP · Голографический принцип K3

**Proof:** `not_proved` · **Implementation:** `not_implemented` · **Independent review:** `not_reviewed`

**Definition:** Два крайних коэффициента не определяют середину в общем случае; реконструкция требует инъективного генератора или нулевой условной энтропии середины.

**Formula:** ∂a=(a₀,aₙ₋₁); injective a↦(∂a,θ); H(interior|boundary,Θ)=0.

**Carrier:** Отображение профиля на крайние группы и параметры генератора θ.

**Typed signature:** `∂:C→A×A; reconstruction requires injectivity of a↦(∂a,θ)`

**Well-definedness:** Реконструкция возможна только на ограниченном классе, где генератор инъективен.

**Boundary:** (1,0,2) и (1,7,2) имеют одинаковые края, но значения отличаются на 7000.

**Classical crosswalk:** Инъективность кодирования, достаточная статистика, условная энтропия.

**Assumptions:** n≥3; класс профилей и θ объявлены; вероятностная версия задаёт joint law.

**Proof obligations:** Доказать/опровергнуть инъективность.; Задать генератор.; Не переносить физическую голографию по аналогии.

**Next obligation:** Задать класс генерации и доказать инъективность.

**Finite fixture:** ∂a=∂b=(1,2), Val differs by 7000
