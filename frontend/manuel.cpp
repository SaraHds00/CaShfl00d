#include "manuel.h"

// Texte du manuel d'utilisation (HTML simple, affiche dans un QTextBrowser).
// Fichier genere : les caracteres accentues sont ecrits en codes unicode pour que
// le code compile identiquement avec MinGW, MSVC et GCC. Le texte est coupe en trois
// parties pour rester sous la limite de taille des chaines de certains compilateurs.

namespace {

QString partie1()
{
    return QStringLiteral(
        "<h1>Manuel d'utilisation de Ca$hfl00d</h1>\n"
        "<p>Ca$hfl00d est une application de <b>gestion financi\u00e8re personnelle</b> : elle range vos comptes, enregistre vos revenus et vos d\u00e9penses, surveille vos budgets et vous montre en un coup d'\u0153il o\u00f9 va votre argent. Tous les montants sont en <b>FCFA</b>. Vos donn\u00e9es sont conserv\u00e9es dans une base SQLite sur votre ordinateur, aucune connexion Internet n'est n\u00e9cessaire.</p>\n"
        "<p><b>Sommaire</b> :\n"
        "<a href=\"#fenetre\">1. La fen\u00eatre</a> \u00b7\n"
        "<a href=\"#demarrer\">2. Premiers pas</a> \u00b7\n"
        "<a href=\"#pages\">3. Les six pages</a> \u00b7\n"
        "<a href=\"#echange\">4. Importer et exporter</a> \u00b7\n"
        "<a href=\"#apparence\">5. Apparence</a> \u00b7\n"
        "<a href=\"#donnees\">6. Sauvegarde, d\u00e9monstration, r\u00e9initialisation</a> \u00b7\n"
        "<a href=\"#faq\">7. Questions fr\u00e9quentes</a></p>\n"
        "\n"
        "<h2><a name=\"fenetre\"></a>1. D\u00e9couvrir la fen\u00eatre</h2>\n"
        "<p>La fen\u00eatre est compos\u00e9e de cinq zones :</p>\n"
        "<table border=\"1\" cellpadding=\"6\" cellspacing=\"0\" width=\"100%\">\n"
        "<tr><th align=\"left\">Zone</th><th align=\"left\">O\u00f9 ?</th><th align=\"left\">\u00c0 quoi sert-elle ?</th></tr>\n"
        "<tr><td><b>Barre de menus</b></td><td>Tout en haut</td><td><b>Fichier</b> : importer, exporter, ouvrir \u00ab Donn\u00e9es &amp; outils \u00bb, quitter. <b>Affichage</b> : th\u00e8me clair ou sombre, couleur d'accentuation. <b>Aide</b> : ce manuel et la fen\u00eatre \u00ab \u00c0 propos \u00bb.</td></tr>\n"
        "<tr><td><b>Barre d'outils</b></td><td>Sous les menus</td><td>\u00c0 gauche, trois boutons d'action rapide : <b>+ Nouvelle Transaction</b>, <b>+ Compte</b> et <b>+ Budget / Cat\u00e9gorie</b>. \u00c0 droite : le bouton <b>Mode Sombre / Mode Clair</b>, le s\u00e9lecteur de <b>p\u00e9riode</b> (mois et ann\u00e9e) et le nom de la base de donn\u00e9es.</td></tr>\n"
        "<tr><td><b>Barre lat\u00e9rale</b></td><td>\u00c0 gauche</td><td><b>NAVIGATION</b> : les six pages de l'application (cliquez pour changer de page). <b>MES COMPTES ACTIFS</b> : chaque compte avec son solde actuel, en vert s'il est positif et en rouge s'il est n\u00e9gatif ; le lien <b>G\u00e9rer</b> ouvre la page Comptes. <b>PATRIMOINE TOTAL</b> : la somme de tous vos comptes.</td></tr>\n"
        "<tr><td><b>Zone principale</b></td><td>\u00c0 droite</td><td>Affiche la page choisie dans la barre lat\u00e9rale. Si le contenu d\u00e9passe la fen\u00eatre, faites d\u00e9filer avec la molette.</td></tr>\n"
        "<tr><td><b>Barre d'\u00e9tat</b></td><td>Tout en bas</td><td>\u00c0 gauche : l'\u00e9tat de l'application et la confirmation de chaque action (\u00ab Export CSV enregistr\u00e9 \u00bb, \u00ab Th\u00e8me sombre appliqu\u00e9 \u00bb\u2026). \u00c0 droite : le num\u00e9ro du groupe et la version.</td></tr>\n"
        "</table>\n"
        "<p><b>Important \u2014 la p\u00e9riode.</b> Le s\u00e9lecteur <i>Mois / Ann\u00e9e</i> en haut \u00e0 droite commande le tableau de bord, la page Budgets et le filtre de la page Transactions. \u00c0 l'ouverture, il est sur le <b>mois en cours</b> : si vos op\u00e9rations datent d'un autre mois, changez la p\u00e9riode, sinon les chiffres du mois affichent z\u00e9ro.</p>\n"
        "\n"
        "<h2><a name=\"demarrer\"></a>2. Premiers pas</h2>\n"
        "<ol>\n"
        "<li><b>Cr\u00e9er un compte.</b> Cliquez sur <b>+ Compte</b> : saisissez le nom (par exemple \u00ab MTN Mobile Money \u00bb), choisissez le type (Mobile Money, \u00c9pargne, Portefeuille, Banque ou Autre) et le <b>solde initial</b>, c'est-\u00e0-dire l'argent que le compte contient au d\u00e9part. Validez avec <b>Enregistrer</b> : le compte appara\u00eet dans la barre lat\u00e9rale.</li>\n"
        "<li><b>Pr\u00e9parer les cat\u00e9gories.</b> Des cat\u00e9gories de base existent d\u00e9j\u00e0 (Alimentation, Transport, Logement, Sant\u00e9\u2026). Pour en cr\u00e9er une, cliquez sur <b>+ Budget / Cat\u00e9gorie</b> : nom, couleur (bouton de choix de couleur) et <b>plafond mensuel</b> (0 signifie \u00ab aucun plafond \u00bb).</li>\n"
        "<li><b>Saisir une op\u00e9ration.</b> Cliquez sur <b>+ Nouvelle Transaction</b> et renseignez : le <b>type</b> (Revenu ou D\u00e9pense), le <b>montant</b> (sup\u00e9rieur \u00e0 0), la <b>date</b>, le <b>compte</b>, la <b>cat\u00e9gorie</b> (facultative) et une <b>description</b>. Astuce : \u00e9crivez quelques mots-cl\u00e9s dans la description (par exemple bourse ou transport) pour retrouver l'op\u00e9ration avec le champ <b>Rechercher</b> de la page Transactions.</li>\n"
        "<li><b>Regarder le r\u00e9sultat.</b> Ouvrez le <b>Tableau de bord</b> : tout se met \u00e0 jour automatiquement apr\u00e8s chaque enregistrement.</li>\n"
        "</ol>\n"
        "<p>Une confirmation est demand\u00e9e avant toute suppression, car elle est d\u00e9finitive. Supprimer un compte supprime aussi toutes ses transactions.</p>\n"
        "\n"
        "");
}

QString partie2()
{
    return QStringLiteral(
        "<h2><a name=\"pages\"></a>3. Les six pages</h2>\n"
        "<h3>Tableau de bord</h3>\n"
        "<p>C'est la vue d'ensemble du <b>mois choisi</b>. Quatre cartes en haut : <b>Solde global</b> (tous comptes confondus), <b>Revenus du mois</b> (en bleu), <b>D\u00e9penses du mois</b> (en rouge) et <b>Budgets en alerte</b> (nombre de cat\u00e9gories ayant atteint 85 % de leur plafond). Dessous, deux cartes : la <b>r\u00e9partition des d\u00e9penses par cat\u00e9gorie</b> (montant et pourcentage du total) et l'<b>\u00e9tat des plafonds budg\u00e9taires</b> (d\u00e9pens\u00e9 / plafond). Enfin, les <b>5 derni\u00e8res op\u00e9rations</b> ; le lien <b>Voir tout</b> ouvre la page Transactions.</p>\n"
        "<h3>Transactions</h3>\n"
        "<p>La liste de toutes vos op\u00e9rations. Le champ <b>Rechercher</b> filtre en temps r\u00e9el par description, cat\u00e9gorie, compte ou montant. Les listes d\u00e9roulantes filtrent par <b>compte</b>, <b>cat\u00e9gorie</b>, <b>type</b>, <b>mois</b> et <b>ann\u00e9e</b> (choisissez \u00ab Tous les mois \u00bb pour voir toute l'ann\u00e9e). Chaque ligne a deux boutons : <b>Modifier</b> et <b>Supprimer</b>. Sous le tableau, un r\u00e9sum\u00e9 indique le nombre d'op\u00e9rations, le total des revenus et le total des d\u00e9penses affich\u00e9s.</p>\n"
        "<h3>Comptes</h3>\n"
        "<p>Une carte par compte : nom, type, <b>solde initial</b> et <b>solde actuel</b> (solde initial + revenus \u2212 d\u00e9penses). Les boutons <b>\u2191</b> et <b>\u2193</b> changent l'ordre d'affichage (il se retrouve dans la barre lat\u00e9rale). <b>Modifier</b> et <b>Supprimer</b> g\u00e8rent le compte. <b>+ Nouveau compte</b> en cr\u00e9e un autre.</p>\n"
        "<h3>Budgets &amp; Cat\u00e9gories</h3>\n"
        "<p>Une carte par cat\u00e9gorie avec sa couleur, ce qui a \u00e9t\u00e9 d\u00e9pens\u00e9 <b>dans le mois choisi</b> et le plafond. La barre de progression est <b>verte</b> sous 85 %, <b>orange</b> entre 85 % et 100 % (alerte), <b>rouge</b> au-del\u00e0 (d\u00e9passement). Une cat\u00e9gorie sans plafond affiche seulement la d\u00e9pense du mois.</p>\n"
        "<h3>R\u00e9currences</h3>\n"
        "<p>Pour les op\u00e9rations qui reviennent (loyer, abonnement, salaire). <b>+ Nouvelle r\u00e9currence</b> demande un libell\u00e9, le type, le montant, le compte, la cat\u00e9gorie, la <b>fr\u00e9quence</b> (hebdomadaire, mensuelle ou annuelle) et la <b>prochaine \u00e9ch\u00e9ance</b>. Le tableau indique l'\u00e9ch\u00e9ance : un rep\u00e8re signale celles qui sont proches ou <b>\u00e9chues</b>. <b>Ex\u00e9cuter maintenant</b> cr\u00e9e les transactions de toutes les \u00e9ch\u00e9ances arriv\u00e9es \u00e0 terme (y compris celles manqu\u00e9es pendant une absence) et d\u00e9cale la prochaine date. <b>Activer</b> met une r\u00e9currence en pause ou la relance.</p>\n"
        "<h3>Donn\u00e9es &amp; Outils</h3>\n"
        "<p>Le centre de contr\u00f4le : import/export, apparence, sauvegarde, donn\u00e9es de d\u00e9monstration et r\u00e9initialisation (voir les sections suivantes).</p>\n"
        "\n"
        "");
}

QString partie3()
{
    return QStringLiteral(
        "<h2><a name=\"echange\"></a>4. Importer et exporter vos donn\u00e9es</h2>\n"
        "<p><b>Exporter</b> : dans <i>Donn\u00e9es &amp; Outils</i> (ou menu <i>Fichier &gt; Exporter</i>), cliquez sur <b>Exporter CSV</b>, <b>JSON</b> ou <b>XML</b>, choisissez le dossier et le nom du fichier. Le CSV s'ouvre directement dans Excel ; JSON et XML contiennent en plus les comptes (type, solde initial) et les cat\u00e9gories (couleur, plafond).</p>\n"
        "<p><b>Importer</b> : cliquez sur <b>Importer\u2026</b> et choisissez un fichier .csv, .json ou .xml. Le format est reconnu par l'extension. R\u00e8gles \u00e0 conna\u00eetre :</p>\n"
        "<ul>\n"
        "<li><b>Tout ou rien</b> : le fichier est d'abord v\u00e9rifi\u00e9 en entier. \u00c0 la moindre erreur, <b>rien n'est import\u00e9</b> et un message liste les premi\u00e8res lignes en cause (\u00ab Ligne 3 : montant invalide\u2026 \u00bb). Corrigez le fichier puis recommencez.</li>\n"
        "<li><b>Doublons ignor\u00e9s</b> : une op\u00e9ration identique \u00e0 une op\u00e9ration existante (m\u00eame date, compte, cat\u00e9gorie, type, montant et description) n'est pas ajout\u00e9e une seconde fois. Importer deux fois le m\u00eame fichier ne double donc pas vos chiffres.</li>\n"
        "<li><b>Comptes et cat\u00e9gories inconnus</b> sont cr\u00e9\u00e9s automatiquement.</li>\n"
        "<li>Faites une <b>sauvegarde</b> avant un gros import.</li>\n"
        "</ul>\n"
        "<p>Format CSV attendu (s\u00e9parateur <b>point-virgule</b>, texte UTF-8, premi\u00e8re ligne = en-t\u00eate) :</p>\n"
        "<p><code>Date;Compte;Categorie;Type;Montant;Description</code><br>\n"
        "<code>2026-11-02;MTN Mobile Money;Salaire;Revenu;75000;Allocation mensuelle</code></p>\n"
        "<p>La date s'\u00e9crit AAAA-MM-JJ ou JJ/MM/AAAA ; le type est <i>Revenu</i> ou <i>Depense</i> ; le montant est un nombre positif (les espaces, la virgule d\u00e9cimale et \u00ab FCFA \u00bb sont accept\u00e9s). Une description qui contient un point-virgule doit \u00eatre plac\u00e9e entre guillemets.</p>\n"
        "\n"
        "<h2><a name=\"apparence\"></a>5. Apparence : th\u00e8me clair, th\u00e8me sombre et couleur</h2>\n"
        "<p>Le bouton <b>Mode Sombre</b> de la barre d'outils (ou le menu <i>Affichage</i>, ou la page <i>Donn\u00e9es &amp; Outils</i>) bascule entre les deux th\u00e8mes ; il devient <b>Mode Clair</b> une fois le th\u00e8me sombre actif. <b>Couleur d'accentuation\u2026</b> ouvre un s\u00e9lecteur de couleur : elle s'applique aux boutons principaux, \u00e0 la page active du menu et aux liens. <b>Couleur par d\u00e9faut</b> r\u00e9tablit le vert d'origine. Vos choix sont <b>m\u00e9moris\u00e9s</b> : l'application se rouvre comme vous l'avez laiss\u00e9e.</p>\n"
        "\n"
        "<h2><a name=\"donnees\"></a>6. Sauvegarde, d\u00e9monstration et r\u00e9initialisation</h2>\n"
        "<ul>\n"
        "<li><b>Sauvegarder\u2026 / Restaurer\u2026</b> : copie la base dans un fichier de votre choix, ou remplace les donn\u00e9es actuelles par une sauvegarde pr\u00e9c\u00e9dente.</li>\n"
        "<li><b>Charger la d\u00e9mo</b> : remplit une <b>base vide</b> avec trois comptes et une ann\u00e9e d'op\u00e9rations d'exemple, pour essayer l'application ou pr\u00e9parer une pr\u00e9sentation.</li>\n"
        "<li><b>Exemple du prototype</b> : charge un jeu de donn\u00e9es pr\u00e9cis (trois comptes, quatre budgets, cinq op\u00e9rations de novembre 2026, patrimoine de 198 000 FCFA) pour reproduire l'\u00e9cran de la maquette. Choisissez ensuite <b>Novembre 2026</b> dans la p\u00e9riode.</li>\n"
        "<li><b>R\u00e9initialiser toutes les donn\u00e9es</b> : supprime d\u00e9finitivement comptes, transactions, budgets et r\u00e9currences, apr\u00e8s confirmation. Les cat\u00e9gories de base sont recr\u00e9\u00e9es.</li>\n"
        "</ul>\n"
        "<p>Ces boutons de d\u00e9monstration sont <b>facultatifs</b> : l'application d\u00e9marre vide et fonctionne parfaitement sans eux.</p>\n"
        "\n"
        "<h2><a name=\"faq\"></a>7. Questions fr\u00e9quentes</h2>\n"
        "<table border=\"1\" cellpadding=\"6\" cellspacing=\"0\" width=\"100%\">\n"
        "<tr><th align=\"left\">Probl\u00e8me</th><th align=\"left\">Solution</th></tr>\n"
        "<tr><td>Le tableau de bord affiche 0 FCFA partout.</td><td>V\u00e9rifiez la <b>p\u00e9riode</b> en haut \u00e0 droite : elle est sur le mois en cours par d\u00e9faut.</td></tr>\n"
        "<tr><td>Je ne vois pas une op\u00e9ration.</td><td>Sur la page Transactions, remettez les filtres sur \u00ab Tous\u2026 \u00bb et videz le champ de recherche.</td></tr>\n"
        "<tr><td>Le bouton \u00ab + Nouvelle Transaction \u00bb dit de cr\u00e9er un compte.</td><td>Une transaction doit appartenir \u00e0 un compte : cr\u00e9ez d'abord un compte avec <b>+ Compte</b>.</td></tr>\n"
        "<tr><td>Mon import est refus\u00e9.</td><td>Lisez le message : il donne la ligne et la nature de l'erreur. Rien n'a \u00e9t\u00e9 modifi\u00e9, vous pouvez corriger et recommencer.</td></tr>\n"
        "<tr><td>J'ai supprim\u00e9 quelque chose par erreur.</td><td>Les suppressions sont d\u00e9finitives : utilisez <b>Restaurer\u2026</b> avec une sauvegarde r\u00e9cente.</td></tr>\n"
        "</table>");
}

} // namespace

QString ManuelUtilisation::html()
{
    return partie1() + partie2() + partie3();
}
