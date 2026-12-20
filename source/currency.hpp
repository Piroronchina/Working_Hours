#pragma once
#include "i18n.hpp"
#include <string>
#include <map>
#include <set>
#include <vector>
#include <cstdint>

namespace z {
using std::string;
using std::to_string;
using Money = int64_t; // minor units for the record's own currency
constexpr Money maxAmount=999999999999LL;
struct Currency {
    string symbol,ukName,enName;
    const string& name()const{return isEnglish()?enName:ukName;}
    int digits;
    Money scale()const {return digits==0?1:digits==2?100:digits==3?1000:10000;}
};
// Current ISO 4217 list with numeric minor-unit precision. Names localized
// from Unicode CLDR via Intl.DisplayNames. Signs are display labels only.
inline const std::map<string,Currency> currencies={
    {"AED",{"\u20c3","Дирхам ОАЕ","United Arab Emirates Dirham",2}},
    {"AFN",{"؋","Афганський афгані","Afghan Afghani",2}},
    {"ALL",{"L","Албанський лек","Albanian Lek",2}},
    {"AMD",{"֏","Вірменський драм","Armenian Dram",2}},
    {"AOA",{"Kz","Ангольська кванза","Angolan Kwanza",2}},
    {"ARS",{"AR$","Аргентинський песо","Argentine Peso",2}},
    {"AUD",{"A$","Австралійський долар","Australian Dollar",2}},
    {"AWG",{"Afl.","Арубський флорин","Aruban Florin",2}},
    {"AZN",{"₼","Азербайджанський манат","Azerbaijani Manat",2}},
    {"BAM",{"KM","Конвертована марка Боснії і Герцеговини","Bosnia-Herzegovina Convertible Mark",2}},
    {"BBD",{"Bds$","Барбадоський долар","Barbadian Dollar",2}},
    {"BDT",{"৳","Бангладеська така","Bangladeshi Taka",2}},
    {"BHD",{"د.ب","Бахрейнський динар","Bahraini Dinar",3}},
    {"BIF",{"FBu","Бурундійський франк","Burundian Franc",0}},
    {"BMD",{"BD$","Бермудський долар","Bermudian Dollar",2}},
    {"BND",{"B$","Брунейський долар","Brunei Dollar",2}},
    {"BOB",{"Bs.","Болівійський болівіано","Bolivian Boliviano",2}},
    {"BOV",{"BOV","Болівійський мвдол","Bolivian Mvdol",2}},
    {"BRL",{"R$","Бразильський реал","Brazilian Real",2}},
    {"BSD",{"B$","Багамський долар","Bahamian Dollar",2}},
    {"BTN",{"Nu.","Бутанський нгултрум","Bhutanese Ngultrum",2}},
    {"BWP",{"P","Ботсванська пула","Botswanan Pula",2}},
    {"BYN",{"Br","Білоруський рубль","Belarusian Rouble",2}},
    {"BZD",{"BZ$","Белізький долар","Belize Dollar",2}},
    {"CAD",{"CA$","Канадський долар","Canadian Dollar",2}},
    {"CDF",{"FC","Конголезький франк","Congolese Franc",2}},
    {"CHE",{"WIR€","Євро WIR","WIR Euro",2}},
    {"CHF",{"Fr.","Швейцарський франк","Swiss Franc",2}},
    {"CHW",{"CHW","Франк WIR","WIR Franc",2}},
    {"CLF",{"UF","Чилійська розрахункова одиниця UF","Chilean Unit of Account (UF)",4}},
    {"CLP",{"CL$","Чилійський песо","Chilean Peso",0}},
    {"CNY",{"CN¥","Китайський юань","Chinese Yuan",2}},
    {"COP",{"CO$","Колумбійський песо","Colombian Peso",2}},
    {"COU",{"UVR","Колумбійська одиниця реальної вартості","Colombian Real Value Unit",2}},
    {"CRC",{"₡","Костариканський колон","Costa Rican Colón",2}},
    {"CUP",{"CU$","Кубинський песо","Cuban Peso",2}},
    {"CVE",{"Esc","Ескудо Кабо-Верде","Cape Verdean Escudo",2}},
    {"CZK",{"Kč","Чеська крона","Czech Koruna",2}},
    {"DJF",{"Fdj","Джибутійський франк","Djiboutian Franc",0}},
    {"DKK",{"kr","Данська крона","Danish Krone",2}},
    {"DOP",{"RD$","Домініканський песо","Dominican Peso",2}},
    {"DZD",{"د.ج","Алжирський динар","Algerian Dinar",2}},
    {"EGP",{"E£","Єгипетський фунт","Egyptian Pound",2}},
    {"ERN",{"Nfk","Еритрейська накфа","Eritrean Nakfa",2}},
    {"ETB",{"Br","Ефіопський бир","Ethiopian Birr",2}},
    {"EUR",{"€","Євро","Euro",2}},
    {"FJD",{"FJ$","Фіджійський долар","Fijian Dollar",2}},
    {"FKP",{"FK£","Фунт Фолклендських островів","Falkland Islands Pound",2}},
    {"GBP",{"£","Британський фунт стерлінгів","British Pound",2}},
    {"GEL",{"₾","Грузинський ларі","Georgian Lari",2}},
    {"GHS",{"GH₵","Ганський седі","Ghanaian Cedi",2}},
    {"GIP",{"GI£","Гібралтарський фунт","Gibraltar Pound",2}},
    {"GMD",{"D","Гамбійський даласі","Gambian Dalasi",2}},
    {"GNF",{"FG","Гвінейський франк","Guinean Franc",0}},
    {"GTQ",{"Q","Гватемальський кетсаль","Guatemalan Quetzal",2}},
    {"GYD",{"GY$","Гаянський долар","Guyanaese Dollar",2}},
    {"HKD",{"HK$","Гонконгський долар","Hong Kong Dollar",2}},
    {"HNL",{"L","Гондураська лемпіра","Honduran Lempira",2}},
    {"HTG",{"G","Гаїтянський гурд","Haitian Gourde",2}},
    {"HUF",{"Ft","Угорський форинт","Hungarian Forint",2}},
    {"IDR",{"Rp","Індонезійська рупія","Indonesian Rupiah",2}},
    {"ILS",{"₪","Ізраїльський новий шекель","Israeli New Shekel",2}},
    {"INR",{"₹","Індійська рупія","Indian Rupee",2}},
    {"IQD",{"ع.د","Іракський динар","Iraqi Dinar",3}},
    {"IRR",{"﷼","Іранський ріал","Iranian Rial",2}},
    {"ISK",{"kr","Ісландська крона","Icelandic Króna",0}},
    {"JMD",{"J$","Ямайський долар","Jamaican Dollar",2}},
    {"JOD",{"د.ا","Йорданський динар","Jordanian Dinar",3}},
    {"JPY",{"¥","Японська єна","Japanese Yen",0}},
    {"KES",{"KSh","Кенійський шилінг","Kenyan Shilling",2}},
    {"KGS",{"\u20c0","Киргизький сом","Kyrgyz Som",2}},
    {"KHR",{"៛","Камбоджійський рієль","Cambodian Riel",2}},
    {"KMF",{"CF","Коморський франк","Comorian Franc",0}},
    {"KPW",{"₩","Північнокорейська вона","North Korean Won",2}},
    {"KRW",{"₩","Південнокорейська вона","South Korean Won",0}},
    {"KWD",{"د.ك","Кувейтський динар","Kuwaiti Dinar",3}},
    {"KYD",{"CI$","Долар Кайманових островів","Cayman Islands Dollar",2}},
    {"KZT",{"₸","Казахстанський тенге","Kazakhstani Tenge",2}},
    {"LAK",{"₭","Лаоський кіп","Laotian Kip",2}},
    {"LBP",{"ل.ل","Ліванський фунт","Lebanese Pound",2}},
    {"LKR",{"Rs","Шрі-ланкійська рупія","Sri Lankan Rupee",2}},
    {"LRD",{"L$","Ліберійський долар","Liberian Dollar",2}},
    {"LSL",{"L","Лесотський лоті","Lesotho Loti",2}},
    {"LYD",{"ل.د","Лівійський динар","Libyan Dinar",3}},
    {"MAD",{"د.م.","Марокканський дирхам","Moroccan Dirham",2}},
    {"MDL",{"L","Молдовський лей","Moldovan Leu",2}},
    {"MGA",{"Ar","Малагасійський аріарі","Malagasy Ariary",2}},
    {"MKD",{"ден","Македонський денар","Macedonian Denar",2}},
    {"MMK",{"K","Кʼят Мʼянми","Myanmar Kyat",2}},
    {"MNT",{"₮","Монгольський тугрик","Mongolian Tugrik",2}},
    {"MOP",{"MOP$","Патака Макао","Macanese Pataca",2}},
    {"MRU",{"UM","Мавританська угія","Mauritanian Ouguiya",2}},
    {"MUR",{"Rs","Маврикійська рупія","Mauritian Rupee",2}},
    {"MVR",{"\u20c2","Мальдівська руфія","Maldivian Rufiyaa",2}},
    {"MWK",{"MK","Малавійська квача","Malawian Kwacha",2}},
    {"MXN",{"MX$","Мексиканський песо","Mexican Peso",2}},
    {"MXV",{"UDI","Мексиканський юнідад де інверсіон","Mexican Investment Unit",2}},
    {"MYR",{"RM","Малайзійський рингіт","Malaysian Ringgit",2}},
    {"MZN",{"MT","Мозамбіцький метикал","Mozambican Metical",2}},
    {"NAD",{"N$","Намібійський долар","Namibian Dollar",2}},
    {"NGN",{"₦","Нігерійська найра","Nigerian Naira",2}},
    {"NIO",{"C$","Нікарагуанська кордоба","Nicaraguan Córdoba",2}},
    {"NOK",{"kr","Норвезька крона","Norwegian Krone",2}},
    {"NPR",{"रू","Непальська рупія","Nepalese Rupee",2}},
    {"NZD",{"NZ$","Новозеландський долар","New Zealand Dollar",2}},
    {"OMR",{"\u20c4","Оманський ріал","Omani Rial",3}},
    {"PAB",{"B/.","Панамське бальбоа","Panamanian Balboa",2}},
    {"PEN",{"S/","Перуанський новий сол","Peruvian Sol",2}},
    {"PGK",{"K","Кіна Папуа-Нової Ґвінеї","Papua New Guinean Kina",2}},
    {"PHP",{"₱","Філіппінський песо","Philippine Peso",2}},
    {"PKR",{"Rs","Пакистанська рупія","Pakistani Rupee",2}},
    {"PLN",{"zł","Польський злотий","Polish Zloty",2}},
    {"PYG",{"₲","Парагвайський гуарані","Paraguayan Guarani",0}},
    {"QAR",{"ر.ق","Катарський ріал","Qatari Riyal",2}},
    {"RON",{"lei","Румунський лей","Romanian Leu",2}},
    {"RSD",{"дин.","Сербський динар","Serbian Dinar",2}},
    {"RUB",{"₽","Російський рубль","Russian Rouble",2}},
    {"RWF",{"FRw","Руандійський франк","Rwandan Franc",0}},
    {"SAR",{"\u20c1","Саудівський ріал","Saudi Riyal",2}},
    {"SBD",{"SI$","Долар Соломонових Островів","Solomon Islands Dollar",2}},
    {"SCR",{"Rs","Сейшельська рупія","Seychellois Rupee",2}},
    {"SDG",{"ج.س","Суданський фунт","Sudanese Pound",2}},
    {"SEK",{"kr","Шведська крона","Swedish Krona",2}},
    {"SGD",{"S$","Сінгапурський долар","Singapore Dollar",2}},
    {"SHP",{"SH£","Фунт острова Святої Єлени","St Helena Pound",2}},
    {"SLE",{"Le","Леоне Сьєрра-Леоне","Sierra Leonean Leone",2}},
    {"SOS",{"Sh","Сомалійський шилінг","Somali Shilling",2}},
    {"SRD",{"SR$","Суринамський долар","Surinamese Dollar",2}},
    {"SSP",{"SS£","Південносуданський фунт","South Sudanese Pound",2}},
    {"STN",{"Db","Добра Сан-Томе і Прінсіпі","São Tomé & Príncipe Dobra",2}},
    {"SVC",{"₡","Сальвадорський колон","Salvadoran Colón",2}},
    {"SYP",{"ل.س","Сирійський фунт","Syrian Pound",2}},
    {"SZL",{"E","Свазілендський лілангені","Swazi Lilangeni",2}},
    {"THB",{"฿","Таїландський бат","Thai Baht",2}},
    {"TJS",{"сом.","Таджицький сомоні","Tajikistani Somoni",2}},
    {"TMT",{"m","Туркменський манат","Turkmenistani Manat",2}},
    {"TND",{"د.ت","Туніський динар","Tunisian Dinar",3}},
    {"TOP",{"T$","Тонганська паанга","Tongan Paʻanga",2}},
    {"TRY",{"₺","Турецька ліра","Turkish Lira",2}},
    {"TTD",{"TT$","Долар Тринідаду і Тобаго","Trinidad & Tobago Dollar",2}},
    {"TWD",{"NT$","Новий тайванський долар","New Taiwan Dollar",2}},
    {"TZS",{"TSh","Танзанійський шилінг","Tanzanian Shilling",2}},
    {"UAH",{"₴","Українська гривня","Ukrainian Hryvnia",2}},
    {"UGX",{"USh","Угандійський шилінг","Ugandan Shilling",0}},
    {"USD",{"$","Долар США","US Dollar",2}},
    {"USN",{"USN","Долар США (наступного дня)","US Dollar (Next Day)",2}},
    {"UYI",{"UI","Уругвайський песо в індексованих одиницях","Uruguayan Peso (Indexed Units)",0}},
    {"UYU",{"$U","Уругвайський песо","Uruguayan Peso",2}},
    {"UYW",{"UP","Уругвайська пенсійна одиниця","Uruguayan Nominal Wage Index Unit",4}},
    {"UZS",{"сўм","Узбецький сум","Uzbekistani Som",2}},
    {"VED",{"Bs.D","Венесуельський цифровий болівар","Venezuelan Digital Bolívar",2}},
    {"VES",{"Bs.S","Венесуельський суверенний болівар","Venezuelan Sovereign Bolívar",2}},
    {"VND",{"₫","Вʼєтнамський донг","Vietnamese Dong",0}},
    {"VUV",{"VT","Вануатський вату","Vanuatu Vatu",0}},
    {"WST",{"WS$","Самоанська тала","Samoan Tala",2}},
    {"XAD",{"XAD","Арабський розрахунковий динар","Arab Accounting Dinar",2}},
    {"XAF",{"FCFA","Центральноафриканський франк","Central African CFA Franc",0}},
    {"XCD",{"EC$","Східнокарибський долар","East Caribbean Dollar",2}},
    {"XCG",{"Cg","Карибський гульден","Caribbean Guilder",2}},
    {"XOF",{"CFA","Західноафриканський франк","West African CFA Franc",0}},
    {"XPF",{"CFP","Тихоокеанський франк CFP","CFP Franc",0}},
    {"YER",{"ر.ي","Єменський ріал","Yemeni Rial",2}},
    {"ZAR",{"R","Південноафриканський ранд","South African Rand",2}},
    {"ZMW",{"ZK","Замбійська квача","Zambian Kwacha",2}},
    {"ZWG",{"ZiG","Зімбабвійський золотий","Zimbabwean Gold",2}},
};
inline const Currency& unit(const string& code){return currencies.at(code);}
// Older fonts can lack individual signs. Keep the canonical symbol for CSV
// and search, and choose a readable alternative for the current desktop.
inline const std::map<string,string> fallbackSigns={
    {"KGS","сом"},{"SAR","ر.س"},{"MVR","Rf"},{"AED","د.إ"},{"OMR","ر.ع."}
};
inline std::map<string,string> localSigns;
inline const string& sign(const string& code){
    auto it=localSigns.find(code);
    return it==localSigns.end()?unit(code).symbol:it->second;
}
inline string caption(const string&code){
    return sign(code)==code?code:code+"  "+sign(code);
}
inline string shortSign(const string&code){
    static const std::set<string> shared=[]{
        std::set<string> seen,reused;
        for(auto&kv:currencies)if(!seen.insert(sign(kv.first)).second)reused.insert(sign(kv.first));
        return reused;
    }();
    return shared.count(sign(code))?caption(code):sign(code);
}
inline string decimal(Money v,const string&code,bool always=true,bool groups=true){
    const auto &currency=unit(code);
    Money a=v<0?-v:v,scale=currency.scale();
    auto s=to_string(a/scale);
    if(groups)for(int j=int(s.size())-3;j>0;j-=3)s.insert(j," ");
    if(currency.digits&&(always||a%scale))s+=decimalPoint()+to_string(scale+a%scale).substr(1);
    return (v<0?"-":"")+s;
}
inline string amount(Money v,const string&code,bool precise=false){return decimal(v,code,precise)+" "+shortSign(code);}
inline string labeledAmount(Money v,const string&code){
    return decimal(v,code)+(sign(code)==code?string():" "+sign(code));
}
inline string editable(Money v,const string&code){return decimal(v,code,true,false);}
inline string example(const string&code){return amount(unit(code).scale()*24+unit(code).scale()/2,code,true);}
inline Money parseMoney(const string&input,const string&code="PLN"){
    auto start=input.find_first_not_of(" \t\r\n");
    if(start==string::npos)return -1;
    auto s=input.substr(start,input.find_last_not_of(" \t\r\n")-start+1);
    int d=unit(code).digits;
    Money number=0;
    int decimals=-1;
    for(size_t i=0;i<s.size();++i){
        char ch=s[i];
        if((ch=='.'||ch==',')&&decimals==-1&&i){decimals=0;continue;}
        if(ch<'0'||ch>'9')return -1;
        if(decimals>=0&&++decimals>d)return -1;
        number=number*10+ch-'0';
        if(number>maxAmount)return -1;
    }
    if(!decimals)return -1;
    for(int i=decimals<0?0:decimals;i<d;i++)number*=10;
    return number<=maxAmount?number:-1;
}
inline string numberHint(const string&code){
    int digits=unit(code).digits;
    return digits?code+msg::positiveAmount()+example(code)+".":code+msg::wholeAmount();
}
} // namespace z
