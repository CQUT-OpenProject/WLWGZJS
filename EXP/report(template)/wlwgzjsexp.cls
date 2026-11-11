%% Copyright 2026 CQUT-OpenProject
%%
%% This work may be distributed and/or modified under the
%% conditions of the LaTeX Project Public License, version 1.3c.
%%
\NeedsTeXFormat{LaTeX2e}
\ProvidesClass{wlwgzjsexp}[2026/11/11 WLWGZJS experiment report]

\DeclareOption*{\PassOptionsToClass{\CurrentOption}{cqutreport}}
\ProcessOptions\relax
\LoadClass{cqutreport}

\RequirePackage[
  a4paper,
  top=2.54cm,
  bottom=2.54cm,
  left=3.175cm,
  right=3.175cm,
  headheight=14pt,
  headsep=0.6cm,
  footskip=1.0cm
]{geometry}
\RequirePackage{array}
\RequirePackage{fancyhdr}
\RequirePackage{hyperref}

\hypersetup{hidelinks}
\newcommand{\reportcourse}{}
\newcommand{\reporttitle}{}
\newcommand{\reportdepartment}{}
\newcommand{\reportclass}{}
\newcommand{\reportname}{}
\newcommand{\reportstudentid}{}
\newcommand{\reportteacher}{}
\newcommand{\reportdate}{}
\newcommand{\reportheadercourse}{}

\AtBeginDocument{%
  \hypersetup{pdftitle={\reporttitle},pdfsubject={\reportcourse}}%
}

\ctexset{
  section = {
    format = \centering\heiti\zihao{3},
    number = \arabic{section},
    aftername = \quad,
    beforeskip = 0.4cm,
    afterskip = 0.7cm
  },
  subsection = {
    format = \heiti\zihao{4},
    number = \thesection.\arabic{subsection},
    aftername = \quad,
    beforeskip = 0.4cm,
    afterskip = 0.3cm
  }
}

\fancypagestyle{reportbody}{%
  \fancyhf{}%
  \fancyhead[L]{\songti\zihao{-5}重庆理工大学实验报告}%
  \fancyhead[R]{\songti\zihao{-5}\reportheadercourse}%
  \fancyfoot[C]{\zihao{-5}\thepage}%
  \renewcommand{\headrulewidth}{0.4pt}%
  \renewcommand{\footrulewidth}{0pt}%
}

\newcommand{\coverfield}[2]{%
  \makebox[2.3cm][s]{#1} &
  \underline{\makebox[7.6cm][c]{#2}}\\[0.55cm]
}

\newcommand{\makecover}{%
  \begin{titlepage}
    \thispagestyle{empty}%
    \centering
    \setstretch{1}%
    \vspace*{0.4cm}
    \IfFileExists{assets/cqut-logo-horizontal.png}{%
      \cqutCoverLogoHorizontal[11.2cm]%
    }{{\heiti\fontsize{28pt}{34pt}\selectfont 重庆理工大学}}\par
    \vspace{1.1cm}
    {\heiti\bfseries\fontsize{42pt}{50pt}\selectfont 实验报告\par}
    \vspace{2.1cm}
    {\songti\bfseries\zihao{3}
      \setlength{\tabcolsep}{0pt}
      \begin{tabular}{r@{\hspace{0.4cm}}c}
        课程 & \underline{\makebox[9.1cm][c]{\reportcourse}}\\[0.55cm]
        题目 & \underline{\makebox[9.1cm][c]{\reporttitle}}
      \end{tabular}\par
    }
    \vspace{3.8cm}
    {\songti\zihao{3}
      \setlength{\tabcolsep}{0pt}
      \begin{tabular}{r@{\hspace{0.25cm}}l}
        \coverfield{院系名称}{\reportdepartment}
        \coverfield{班\hfill 级}{\reportclass}
        \makebox[2.3cm][s]{学生姓名} &
        \underline{\makebox[2.7cm][c]{\reportname}}%
        \makebox[1.2cm][c]{学号}%
        \underline{\makebox[3.7cm][c]{\reportstudentid}}\\[0.55cm]
        \coverfield{任课教师}{\reportteacher}
        \coverfield{时\hfill 间}{\reportdate}
      \end{tabular}\par
    }
    \vfill
  \end{titlepage}%
}

\newcommand{\answerspace}[1]{\par\vspace*{#1}}

\let\cqut@savedBeginReportBody\cqutBeginReportBody
\renewcommand{\cqutBeginReportBody}{%
  \cqut@savedBeginReportBody
  \pagestyle{reportbody}%
  % 原稿封面计入总页数，正文从第 2 页开始。
  \setcounter{page}{2}%
  \setstretch{1}%
  \fontsize{12pt}{18pt}\selectfont
}

\endinput
