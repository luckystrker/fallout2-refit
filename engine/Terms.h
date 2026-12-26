// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
// Prefer the current translation and any modded captions supplied by the
// engine. Provide a short equivalent for the other UI language. Object names,
// story text, dialogue, perks and any custom anatomy belong to game data.
Str term(const char* source,const Phrase& fallback){
    auto native=label(source);
    if(!native.empty() && usesCyrillic(native)!=uiEnglish)return native;
    return fallback();
}
constexpr Phrase skillLabels[]={
    {"Лёгкое оружие","Small Guns"},{"Тяжёлое оружие","Big Guns"},{"Энергетическое оружие","Energy Weapons"},
    {"Рукопашный бой","Unarmed"},{"Холодное оружие","Melee Weapons"},{"Метание","Throwing"},
    {"Первая помощь","First Aid"},{"Доктор","Doctor"},{"Скрытность","Sneak"},{"Взлом","Lockpick"},
    {"Кража","Steal"},{"Ловушки","Traps"},{"Наука","Science"},{"Ремонт","Repair"},
    {"Красноречие","Speech"},{"Торговля","Barter"},{"Азартные игры","Gambling"},{"Скиталец","Outdoorsman"}
};
constexpr Phrase skillHelp[]={
    {"Точность при стрельбе из пистолетов, винтовок и другого лёгкого оружия.",
     "Accuracy with pistols, rifles and other small firearms."},
    {"Точность при стрельбе из тяжёлого оружия, в том числе пулемётов.",
     "Accuracy with heavy weapons such as miniguns and rocket launchers."},
    {"Точность при стрельбе из лазерного и плазменного оружия.",
     "Accuracy with laser and plasma weapons."},
    {"Удары руками, ногами и оружием для рукопашного боя.",
     "Fighting with punches, kicks and unarmed weapons."},
    {"Умение обращаться с ножами, копьями и другим холодным оружием.",
     "Fighting with knives, spears and other melee weapons."},
    {"Точность броска гранаты, ножа или другого предмета.",
     "Accuracy when throwing grenades, knives or other objects."},
    {"Лечит лёгкие ранения. Выберите пострадавшего.",
     "Treat minor wounds. Select the injured character."},
    {"Лечит серьёзные ранения и травмы конечностей. Выберите пострадавшего.",
     "Treat serious wounds and crippled limbs. Select the injured character."},
    {"Помогает двигаться незаметно. Повторное применение отключает скрытность.",
     "Move quietly to avoid detection. Use the skill again to stop sneaking."},
    {"Открывает замки дверей и контейнеров. Подходящие инструменты повышают шанс.",
     "Pick locks on doors and containers. The right tools can help."},
    {"Позволяет незаметно взять или подложить предмет.",
     "Take or plant items without being noticed."},
    {"Помогает найти и обезвредить ловушку.",
     "Detect and disarm traps on objects in the area."},
    {"Позволяет изучать устройства и работать с компьютерами.",
     "Examine technology and operate computers."},
    {"Помогает чинить механизмы и электронные устройства.",
     "Fix damaged machinery and electronic devices."},
    {"Помогает убедить собеседника или отстоять свою точку зрения.",
     "Persuade people or talk your way out of trouble."},
    {"Влияет на условия обмена товарами.",
     "Influences the prices you can negotiate when trading."},
    {"Помогает выигрывать в азартных играх.",
     "Improves your chances in games of chance."},
    {"Помогает выжить во время путешествий по пустоши.",
     "Helps you survive while traveling across the wasteland."}
};
static_assert(sizeof(skillLabels)/sizeof(Phrase)==fo::SKILL_count && sizeof(skillHelp)/sizeof(Phrase)==fo::SKILL_count,
    "Skill captions and descriptions must cover all skills");
Str abilityName(int n){
    if(n<0 || n>=fo::SKILL_count)return {};
    return term(game::skill_name(n),skillLabels[n]);
}
Str abilityHelp(int n){
    if(n<0 || n>=fo::SKILL_count)return {};
    return term(game::skill_description(n),skillHelp[n]);
}
constexpr Phrase statLabels[]={
    {"Сила","Strength"},{"Восприятие","Perception"},{"Выносливость","Endurance"},{"Харизма","Charisma"},
    {"Интеллект","Intelligence"},{"Ловкость","Agility"},{"Удача","Luck"},{"Максимум ОЗ","Max Hit Points"},
    {"Максимум ОД","Max Action Points"},{"Класс брони","Armor Class"},{""},{"Урон вблизи","Melee Damage"},
    {"Грузоподъёмность","Carry Weight"},{"Инициатива","Sequence"},{"Скорость лечения","Healing Rate"},
    {"Шанс крит. удара","Critical Chance"},{"Сила крит. удара","Critical Modifier"},
    {"Порог обычного урона","Normal DT"},{"Порог лазера","Laser DT"},{"Порог огня","Fire DT"},
    {"Порог плазмы","Plasma DT"},{"Порог электричества","Electrical DT"},{"Порог ЭМИ","EMP DT"},
    {"Порог взрыва","Explosion DT"},{"Защита от обычного","Normal DR"},{"Защита от лазера","Laser DR"},
    {"Защита от огня","Fire DR"},{"Защита от плазмы","Plasma DR"},{"Защита от тока","Electrical DR"},
    {"Защита от ЭМИ","EMP DR"},{"Защита от взрыва","Explosion DR"},{"Рад. защита","Radiation Resistance"},
    {"Сопр. ядам","Poison Resistance"},{"Возраст","Age"},{"Пол","Sex"},{"Здоровье","Hit Points"},
    {"Отравление","Poison"},{"Облучение","Radiation"}
};
static_assert(sizeof(statLabels)/sizeof(Phrase)==fo::STAT_real_max_stat,"All stat labels");
Str statHelp(int n){
    if(n<0 || n>=fo::STAT_real_max_stat)return {};
    auto source=label(world::stat_data[n].description);
    if(!source.empty() && usesCyrillic(source)!=uiEnglish)return source;
    constexpr Phrase basic[]={
        {"Влияет на урон вблизи, переносимый вес и обращение с оружием.",
         "Affects melee damage, carrying capacity and weapon handling."},
        {"Помогает замечать опасность и попадать по дальним целям.",
         "Helps you notice danger and hit distant targets."},
        {"Влияет на запас здоровья и устойчивость к ядам и радиации.",
         "Affects hit points and resistance to poison and radiation."},
        {"Влияет на общение и размер отряда.",
         "Affects social skills and party size."},
        {"Влияет на варианты ответов и число очков навыков при повышении уровня.",
         "Affects dialogue choices and skill points gained per level."},
        {"Влияет на запас очков действия, класс брони и боевые навыки.",
         "Affects Action Points, Armor Class and combat skills."},
        {"Влияет на шанс критического удара и случайные события.",
         "Affects critical hits and chance events."},
        {"Запас здоровья при полном исцелении.","Your Hit Points when fully healed."},
        {"Сколько очков действия вы получаете в начале хода.","Action Points available at the start of a turn."},
        {"Снижает вероятность попадания по вам.","Reduces the chance that an attack hits you."},{""},
        {"Дополнительный урон в ближнем бою.","Additional damage in close combat."},
        {"Сколько груза вы можете нести без перегруза.","How much you can carry without being encumbered."},
        {"Влияет на очерёдность ходов в бою.","Helps determine turn order in combat."},
        {"Сколько здоровья возвращает отдых.","How many Hit Points you recover when resting."},
        {"Базовая вероятность критического удара.","Base chance to score a critical hit."},
        {"Поправка к тяжести критических попаданий.","Modifier to critical hit severity."}
    };
    if(n<=16)return basic[n]();
    if(n<=23)return tr("Сколько единиц этого урона задерживает броня до расчёта сопротивления.",
                       "Damage Threshold subtracts a fixed amount of this damage before resistance applies.");
    if(n<=30)return tr("Доля оставшегося урона этого типа, которую вы игнорируете.",
                       "Damage Resistance blocks a percentage of this damage after the threshold.");
    if(n==31)return tr("Уменьшает получаемую дозу радиации.","Reduces your exposure to radiation.");
    if(n==32)return tr("Снижает действие яда.","Reduces the effects of poison.");
    if(n==36)return tr("Яд со временем отнимает здоровье.","Poison drains Hit Points over time.");
    if(n==37)return tr("Накопленная доза радиации. Высокие дозы вызывают лучевую болезнь.",
                       "Accumulated radiation. High doses cause radiation sickness.");
    return statLabels[n]();
}
} // namespace refit
