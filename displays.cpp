//
// Created by Dan Evans on 2/6/24.
//
#include "cs_global.h"
#include "cs_compile.h"
#include "cs_interpret.h"
#include <cstring>
#include "ProcessDescriptor.h"
namespace Cstar
{
    extern int GETLNUM(int);
    const char *lookupSym(int, int);
    void lookupSymx();
    const char *arrayName(int);
    const char *opcodes[116] = {"pushstkloc", // 0
                                       "pushstklocri", "",
                                       "movdspbas", "clrchnoseq", "waitall",
                                       "noop",
                                       "jmpseqon", "pushsys",
                                       "mpiinit",
                                       "jmp", // 10
                                       "popjmpfalse",
                                       "",
                                       "str2stk", "pushfm[T]",
                                       "addint", "cudainit", "cudacall",
                                       "getstkfrm2",
                                       "callblk",
                                       "swap", // 20
                                       "pushaelstkloc",
                                       "pushvalue",
                                       "cpystk[T]>[T-1]",
                                       "pushimm",
                                       "", "cnvi2r", "cin",
                                       "outstr",
                                       "outint",
                                       "setwidth/prec", // 30
                                       "end",
                                       "returnv",
                                       "return",
                                       "pushind",
                                       "not", "negate",
                                       "outreal",
                                       "stindstk", "",
                                       "", // 40
                                       "", "", "", "",
                                       "cmpeq",
                                       "cmpne",
                                       "cmplt",
                                       "cmple",
                                       "cmpgt",
                                       "cmpge",  // 50
                                       "or",
                                       "add",
                                       "sub", "", "",
                                       "and",
                                       "times",
                                       "intdiv",
                                       "intmod",
                                       "", // 60
                                       "", "",
                                       "outendl", "recvchvar", "recvch[var]", "send",
                                       "fork", "",
                                       "procend --fork",
                                       "procend --forall",  // 70
                                       "recvch[T]", "",
                                       "pushclsr",
                                       "forall",
                                       "forgrpT-2gtT-1jmp",
                                       "incrT-2ltT-1jmp",
                                       "",
                                       "wakepar", "findprctb", "", // 80
                                       "", "initarr", "zeroarr", "dup", "join", "testvar",
                                       "pushrconfmtbl", "",
                                       "noswitchon",
                                       "noswitchoff",  // 90
                                       "intT2floatT-1",
                                       "sendri", "",
                                       "tststrm",
                                       "tststrmind",
                                       "tststrmstkind",
                                       "", "copymsg", "",
                                       "",  // 100
                                       "lock[T]", "unlock[T]", "",
                                       "ltincr[T-1]jmp",
                                       "blkend",
                                       "seqoff",
                                       "seqon",
                                       "incr[T]imm",
                                       "decr[T]imm",
                                       "add3",  // 110
                                       "pop", "condrel[T]", "cpymsg", "", ""

    };
    static const char *types[] = {"NOTYP", "REALS", "INTS", "BOOLS", "CHARS", "ARRAY", "CHANS", "RECS",
                                "PNTS", "FORWD", "LOCKS", "VOIDS"};
    static const char *states[] = {"READY", "RUNNING", "BLOCKED", "DELAYED", "TERMINATED", "SPINNING"};
    static const char *readstatus[] = {"NONE", "ATCHANNEL", "HASTICKET"};
    static const char *priority[] = {"LOW", "HIGH"};
    static const char *objects[] = {"KONSTANT", "VARIABLE", "TYPE1", "PROZEDURE",
                                    "FUNKTION", "COMPONENT", "STRUCTAG"};
    static const int FuncType = (int)FUNKTION;
    static const int ProcType = (int)PROZEDURE;
    static const int VarType = (int)VARIABLE;
    static const char *nosym = "nosym";
    static const char *prepost[] = {"pre", "post"};
    static const char *sysname[] = {"", "", "", "", "", "", "", "", "", "",
                                    "int()", "", "", "", "", "", "", "", "", "self",
                                    "clock", "seqtime", "myid", "10"};
    static const char *status[] = {"NEVERUSED", "EMPTY    ", "RESERVED ", "FULL     "};

    static struct CurExec
    {
        int functionSymtabIndex;
        int blockTableIndex;
        int functionVarFirst;
        int functionVarLast;
    } curExec = {0, 0, 0, 0};
    static struct FuncLocation
    {
        int tabLoc;
        int codeLoc;
    } *funcLocations = nullptr;
    static int funcMax;
    const char *nameState(enum PROCESSDESCRIPTOR::STATE st)
    {
        return states[st];
    }
    const char *nameRdstatus(enum PROCESSDESCRIPTOR::READSTATUS st)
    {
        return readstatus[st];
    }
    const char *prcsrStatus(enum PROCTAB::STATUS st)
    {
        return status[st];
    }
    void lookupSymx()
    {
        int ix, ct, lst;
        funcMax = 0;
        for (ix = Tx; ix > 0; --ix)
        {
            if ((TAB[ix].OBJ == FuncType || TAB[ix].OBJ == ProcType) && TAB[ix].ADR > 0)
                funcMax += 1;
            if (TAB[ix].NAME[0] == ' ')
                break;
        }
        funcLocations = static_cast<FuncLocation *>(calloc(funcMax + 1, sizeof(FuncLocation)));
        funcLocations[0].tabLoc = funcMax;
        lst = 0;
        for (ix = Tx; ix > 0; --ix)
        {
            if ((TAB[ix].OBJ == FuncType || TAB[ix].OBJ == ProcType) && TAB[ix].ADR > 0)
            {
                ct = lst;
                while (ct >= 0)
                {
                    if (TAB[ix].ADR >= funcLocations[ct].codeLoc)
                        break;
                    funcLocations[ct + 1] = funcLocations[ct];
                    ct -= 1;
                }
                ct += 1;
                funcLocations[ct].tabLoc = ix;
                funcLocations[ct].codeLoc = TAB[ix].ADR;
                lst += 1;
            }
            if (TAB[ix].NAME[0] == ' ')
                break;
        }
    }
    const char *symtabSearch(int symtabIndex, int X, int Y)
    {
        int blockTableIndex;
        int varLast;
        blockTableIndex = TAB[symtabIndex].REF;
        varLast = BTAB[blockTableIndex].LAST;
        while (varLast != 0)
        {
            if (TAB[varLast].ADR == Y && TAB[varLast].LEV == X)
                return TAB[varLast].NAME;
            varLast = TAB[varLast].LINK;
        }
        return nosym;
    }
    const char *lookupSym(int pc, int X, int Y)
    {
        int ix;
        const char *rtn = nosym;
        ix = 2;
        while (ix <= funcLocations[0].tabLoc)
        {
            if (pc < funcLocations[ix].codeLoc)
            {
                rtn = symtabSearch(funcLocations[ix - 1].tabLoc, X, Y);
                break;
            }
            ix += 1;
        }
        if (rtn == nosym)
        {
            ix = funcLocations[0].tabLoc;
            rtn = symtabSearch(funcLocations[ix].tabLoc, X, Y);
        }
        return rtn;
    }
    const char *arrayName(int ref)
    {
        int ix;
        for (ix = Tx; ix >= 0; --ix)
        {
            if (TAB[ix].TYP == ARRAYS && TAB[ix].REF == ref)
                return TAB[ix].NAME;
        }
        return nosym;
    }
    void dumpInst(int ix)
    {
        int F, X, Y;
        const char *op;
        char ibuf[80];
        if (nullptr == funcLocations)
            lookupSymx();
        F = CODE[ix].F;
        X = CODE[ix].X;
        Y = CODE[ix].Y;
        op = (opcodes[F] == nullptr) ? "..." :  opcodes[F];
        switch (F)
        {
            case 0:
            case 1:
            case 73:
                snprintf(ibuf, sizeof ibuf, "%4d: %3d %d,%d %s %s\n", ix,
                         F, X, Y, op, lookupSym(ix, X, Y));
                break;
            case 8:
                snprintf(ibuf, sizeof ibuf, "%4d: %3d %d,%d %s %s\n", ix,
                         F, X, Y, op, sysname[Y]);
                break;
            case 7:
            case 10:
                snprintf(ibuf, sizeof ibuf, "%4d: %3d %d,%d %s %d\n", ix,
                         F, X, Y, op, Y);
                break;
            case 18:
                snprintf(ibuf, sizeof ibuf, "%4d: %3d %d,%d %s %s\n", ix,
                         F, X, Y, op, TAB[Y].NAME);
                curExec.functionSymtabIndex = Y;
                // curExec.blockTableIndex = TAB[Y].REF;
                // curExec.functionVarFirst = BTAB[curExec.blockTableIndex].LASTPAR + 1;
                // curExec.functionVarLast = (BTAB[curExec.blockTableIndex].LAST != 0) ?
                //     BTAB[curExec.blockTableIndex].LAST - 1 : BTAB[curExec.blockTableIndex].LASTPAR;
                break;
            case 17:
            case 19:

                snprintf(ibuf, sizeof ibuf, "%4d: %3d %d,%d %s %s\n", ix,
                         F, X, Y, op, (X == 0) ? "" : TAB[X].NAME);
                break;
            case 23:
            case 110:
                snprintf(ibuf, sizeof ibuf, "%4d: %3d %d,%d %s len=%d\n", ix,
                         F, X, Y, op, X);
                break;

            case 21:
                // snprintf(ibuf, sizeof ibuf, "%4d: %3d %d,%d %s %s\n", ix,
                //          F, X, Y, op, arrayName(Y));
                snprintf(ibuf, sizeof ibuf, "%4d: %3d %d,%d %s\n", ix,
                         F, X, Y, op);
                break;
            case 24:
            case 75:
            case 76:
            case 112:
                snprintf(ibuf, sizeof ibuf, "%4d: %3d %d,%d %s %d\n", ix,
                         F, X, Y, op, Y);
                break;
            case 64:
                snprintf(ibuf, sizeof ibuf, "%4d: %3d %d,%d %s %s\n", ix,
                         F, X, Y, op, lookupSym(ix, X, Y));
                break;
            case 104:
                snprintf(ibuf, sizeof ibuf, "%4d: %3d %d,%d %s %d%s\n", ix,
                         F, X, Y, op, X, (Y == 1) ? ",grprep" :"");
                break;
            case 108:
            case 109:
                snprintf(ibuf, sizeof ibuf, "%4d: %3d %d,%d %s %s %d\n", ix,
                         F, X, Y, op, prepost[Y], X);
                break;
            default:
                snprintf(ibuf, sizeof ibuf, "%4d: %3d %d,%d %s\n", ix, F, X, Y, op);
                break;
        }
        fprintf(STDOUT, "%s", ibuf);
    }
    void dumpLInst(int ix, int *line)
    {
        while (LOCATION[*line] <= ix)
        {
            fprintf(STDOUT, "Line %4d\n", *line);
            ++*line;
        }
        dumpInst(ix);
    }

    void dumpCode()
    {
        int ix;
        int line = 1;
        FuncLocation *fp;
        for (ix = 0; ix < LC; ++ix)
        {
           dumpLInst(ix, &line);
        }
        if (nullptr != funcLocations)
        {
            fprintf(STDOUT, "Function       Code Location\n");
            for (ix = 1; ix <= funcLocations[0].tabLoc; ++ix)
            {
                fp = &funcLocations[ix];
                fprintf(STDOUT, "%s %5d\n", TAB[fp->tabLoc].NAME, fp->codeLoc);
            }
            free(funcLocations);
            funcLocations = nullptr;
        }
    }
    void dumpSymbols()
    {
        int ix;
//        const char *np;
//        ALFA name;
        fprintf(STDOUT, "Symbol Table\n");
        fprintf(STDOUT, "Indx Name           Link     Object  Type Ref Nm Lev   Addr   Size Fref FLev PP\n");
        for (ix = 0; ix <= Tx; ++ix)
        {
            // strcpy(name, TAB[ix].NAME);
            fprintf(STDOUT, "%4d %.14s %4d %10s %5s %3d %2d %3d %6d %6ld %4d %4d %2d\n", ix,
                    TAB[ix].NAME,
                    TAB[ix].LINK,
                    objects[TAB[ix].OBJ],
                    types[TAB[ix].TYP],
                    TAB[ix].REF,
                    TAB[ix].NORMAL,
                    TAB[ix].LEV,
                    TAB[ix].ADR,
                    TAB[ix].SIZE,
                    TAB[ix].FREF,
                    TAB[ix].FORLEV,
                    TAB[ix].PNTPARAM);
        }
    }
    void dumpArrays()
    {
        int ix;
        fprintf(STDOUT, "Array Table\n");
        fprintf(STDOUT, "Indx IxTyp ElTyp ERef Low High ElSz Siz\n");
        for (ix = 0; ix <= A; ++ix)
        {
            fprintf(STDOUT, "%4d %5s %5s %4d %3d %4d %4d %3d\n", ix,
                    types[ATAB[ix].INXTYP],
                    types[ATAB[ix].ELTYP],
                    ATAB[ix].ELREF,
                    ATAB[ix].LOW,
                    ATAB[ix].HIGH,
                    ATAB[ix].ELSIZE,
                    ATAB[ix].SIZE);
        }
    }
    void dumpBlocks()
    {
        int ix, lst, ct;
        fprintf(STDOUT, "Block Table\n");
        fprintf(STDOUT, "  Display\n");
        ix = 1;
        while (ix <= LMAX && DISPLAY[ix] > 0)
        {
            fprintf(STDOUT, "  D%d %d\n", ix, DISPLAY[ix]);
            ix += 1;
        }
        fprintf(STDOUT, "Index  LAST LASTPAR PSIZE VSIZE PARCNT\n");
        for (ix = 0; ix <= Bx; ++ix)
        {
            fprintf(STDOUT, "%5d %5d %7d %5d %5d %6d\n", ix,
                    BTAB[ix].LAST,
                    BTAB[ix].LASTPAR,
                    BTAB[ix].PSIZE,
                    BTAB[ix].VSIZE,
                    BTAB[ix].PARCNT);
        }
        for (ix = Bx; ix >= 1; --ix)
        {
            lst = BTAB[ix].LAST;
            fprintf(STDOUT, "block %d declares\n", ix);
            ct = 0;
            while (lst != 0)
            {
                fprintf(STDOUT, " %s", TAB[lst].NAME);
                if (++ct % 8 == 0)
                {
                    fprintf(STDOUT, "\n");
                }
                lst = TAB[lst].LINK;
            }
            if (ct % 8 != 0)
                fprintf(STDOUT, "\n");
        }
    }
    void dumpReals()
    {
        int ix;
        std::vector<INITPAIR>::const_iterator vi;
        fprintf(STDOUT, "Constant Table\n");
        fprintf(STDOUT, "Indx        Const\n");
        for (ix = 0; ix <= CPNT; ++ix)
        {
            fprintf(STDOUT, "%4d %12.6f\n", ix, CONTABLE[ix]);
        }
        fprintf(STDOUT, "Initial Table\n");
        fprintf(STDOUT, "Indx       IVAL         RVAL\n");
        ix = 0;
        vi = INITABLE.begin();
        while (ix <= ITPNT && vi != INITABLE.end())
        {
            fprintf(STDOUT, "%4d %10d %12.6f\n", ix, (*vi).IVAL, (*vi).RVAL);
            ++ix;
            ++vi;
        }
    }
    void dumpStrings()
    {
        int ix = 0;
        fprintf(STDOUT, "String Table\n");
        while (ix < SX)
        {
            fprintf(STDOUT, "%4d %s\n", ix, &STAB[ix]);
            ix += 1 + (int)strlen(&STAB[ix]);
        }
    }
    void dumpPDES(PROCPNT pd)
    {
        int ix, ppid;
        //        int T;  // process's stack top index
        //        int B;
        //        int PC;  // process's program counter (index into ORDER type CODE array)
        //        int STACKSIZE;  // process's stack size
        //        int DISPLAY[LMAX + 1];
        //        PROCPNT PARENT;
        //        int NUMCHILDREN;
        //        int BASE;
        //        float MAXCHILDTIME;
        //        float TIME;
        //        int FORLEVEL;
        //        int FORINDEX;
        //        int PROCESSOR;
        //        int ALTPROC;
        //        float WAKETIME;
        //        enum STATE
        //        {
        //            READY, RUNNING, BLOCKED, DELAYED, TERMINATED, SPINNING
        //        } STATE;
        //        int PID;
        //        float VIRTUALTIME;
        //        enum READSTATUS
        //        {
        //            NONE, ATCHANNEL, HASTICKET
        //        } READSTATUS;
        //        int FORKCOUNT;
        //        int JOINSEM;
        //        float MAXFORKTIME;
        //        enum PRIORITY
        //        {
        //            LOW, HIGH
        //        } PRIORITY;
        //        bool SEQON;
        //        bool GROUPREP;
        fprintf(STDOUT, "**current stack top: %d\n", pd->T);
        fprintf(STDOUT, "  block table index: %d\n", pd->B);
        fprintf(STDOUT, "         current PC: %d\n", pd->PC);
        fprintf(STDOUT, "          stacksize: %d\n", pd->STACKSIZE);
        fprintf(STDOUT, "            display: %d", pd->DISPLAY[0]);
        for (ix = 1; ix <= LMAX; ++ix)
        {
            fprintf(STDOUT, ", %d", pd->DISPLAY[ix]);
        }
        fprintf(STDOUT, "\n");
        ppid = (pd->PARENT == nullptr) ? -1 : pd->PARENT->PID;
        fprintf(STDOUT, "             parent: %d\n", ppid);
        fprintf(STDOUT, " number of children: %d\n", pd->NUMCHILDREN);
        fprintf(STDOUT, "         stack base: %d\n", pd->BASE);
        fprintf(STDOUT, "     max child time: %f\n", pd->MAXCHILDTIME);
        fprintf(STDOUT, "               time: %f\n", pd->TIME);
        fprintf(STDOUT, "          for level: %d\n", pd->FORLEVEL);
        fprintf(STDOUT, "          for index: %d\n", pd->FORINDEX);
        fprintf(STDOUT, "          processor: %d\n", pd->PROCESSOR);
        fprintf(STDOUT, "      alt processor: %d\n", pd->ALTPROC);
        fprintf(STDOUT, "          wake time: %f\n", pd->WAKETIME);
        fprintf(STDOUT, "              state: %s\n", states[pd->STATE]);
        fprintf(STDOUT, "         process ID: %d\n", pd->PID);
        fprintf(STDOUT, "       virtual time: %f\n", pd->VIRTUALTIME);
        fprintf(STDOUT, "         read staus: %s\n", readstatus[pd->READSTATUS]);
        fprintf(STDOUT, "         fork count: %d\n", pd->FORKCOUNT);
        fprintf(STDOUT, "     join semaphore: %d\n", pd->JOINSEM);
        fprintf(STDOUT, "      max fork time: %f\n", pd->MAXFORKTIME);
        fprintf(STDOUT, "           priority: %s\n", priority[pd->PRIORITY]);
        fprintf(STDOUT, "        sequence on: %s\n", (pd->SEQON) ? "true" : "false");
        fprintf(STDOUT, "          group rep: %s\n", (pd->GROUPREP) ? "true" : "false");
    }
    void snapPDES(InterpLocal *il, PROCESSDESCRIPTOR *pd)
    {
        struct PROCTAB *ptab;
        ptab = &il->PROCTAB[pd->PROCESSOR];
        fprintf(STDOUT, "process ID: %d\n", pd->PID);
        fprintf(STDOUT, "  state: %s\n", states[pd->STATE]);
        fprintf(STDOUT, "  time: %7.1f\n", pd->TIME);
        fprintf(STDOUT, "  wake time: %7.1f\n", pd->WAKETIME);
        fprintf(STDOUT, "  processor: %d%s\n", pd->PROCESSOR, (ptab->RUNPROC == pd) ? " runproc" : "");
        fprintf(STDOUT, "  stack S[T] S[S[T]] %d %d\n", il->S[pd->T], il->S[il->S[pd->T]]);
        fprintf(STDOUT, "  rdstatus: %s\n", nameRdstatus(pd->READSTATUS));
        fprintf(STDOUT, "  priority: %s\n", (pd->PRIORITY == PROCESSDESCRIPTOR::PRIORITY::LOW) ? "LOW" : "HIGH");
        if (pd->STATE == PROCESSDESCRIPTOR::STATE::RUNNING && pd->TIME < il->CLOCK)
        {
            fprintf(STDOUT, "    can dispatch\n");
        } else if (pd->STATE == PROCESSDESCRIPTOR::STATE::READY)
        {
            fprintf(STDOUT, "    ptab RUNPROC %snull\n", (ptab->RUNPROC != nullptr) ? "non-" : "");
            if (ptab->RUNPROC != nullptr)
            {
                fprintf(STDOUT, "        RUNPROC PID %d\n", ptab->RUNPROC->PID);
                fprintf(STDOUT, "        RUNPROC STATE %s\n", states[ptab->RUNPROC->STATE]);
            }
            fprintf(STDOUT, "    ptab VIRTIME %7.1f\n", ptab->VIRTIME);
            fprintf(STDOUT, "    ptab STARTTIME %7.1f\n", ptab->STARTTIME);
        }
    }
    void dumpDeadlock(InterpLocal *il)
    {
        ACTIVEPROCESS *act, *acphead;
        PROCESSDESCRIPTOR *pd;
        PROCTAB *ptab;
        acphead = il->ACPHEAD;
        act = acphead;
        do
        {
            pd = act->PDES;
            //snapPDES(il, pd);
            std::cout << "*** DEADLOCK AT " << GETLNUM(pd->PC - 1) << " IN PROCESS " << pd->PID << std::endl;
            act = act->NEXT;
        }
        while (act != nullptr && act != acphead);
    }
    void dumpChans(InterpLocal *il)
    {
    //         struct Channel {
    //            int HEAD;
    //            int SEM;
    //            ACTPNT WAIT;
    //            float READTIME;
    //            bool MOVED;
    //            int READER;
    //        } CHAN[OPCHMAX+1];
        int ix, pid;
        PROCESSDESCRIPTOR *pdes;
        fprintf(STDOUT, "Channels\n");
        fprintf(STDOUT, "Indx  Head   Sem  WPID   RTime Moved Reader\n");
        for (ix = 0; ix <= OPCHMAX; ++ix)
        {
            if (il->CHAN[ix].HEAD != -1)
            {
                pid = (il->CHAN[ix].WAIT == nullptr) ? -1 : il->CHAN[ix].WAIT->PDES->PID;
                fprintf(STDOUT, "%4d %5d %5d %5d %7.1f %5d %6d\n", ix,
                        il->CHAN[ix].HEAD,
                        il->CHAN[ix].SEM,
                        pid,
                        il->CHAN[ix].READTIME,
                        il->CHAN[ix].MOVED,
                        il->CHAN[ix].READER);
            }
        }
    }
    void dumpStkfrms(InterpLocal *il)
    {
        BLKPNT free;
        int top, first, ix, val;
        fprintf(STDOUT, "STACK USE\n");
        first = 0;
        free = il->STHEAD;
        while (free != nullptr)
        {
            if (first < free->START)
                fprintf(STDOUT, "used %d - %d len %d processor %d\n", first, free->START - 1, free->START - first, il->SLOCATION[first]);
            fprintf(STDOUT, "free %d - %d len %d SLOC %d\n", free->START, free->START + free->SIZE - 1, free->SIZE,
                    il->SLOCATION[free->START]);
            top = free->START;
            first = free->START + free->SIZE;
            free = free->NEXT;
        }
        fprintf(STDOUT, "SLOCATION\n");
        val = il->SLOCATION[0];
        first = ix = 0;
        while (ix < STMAX)
        {
            if (il->SLOCATION[ix] != val)
            {
                fprintf(STDOUT, "first %d last %d val %d\n", first, ix - 1, val);
                first = ix;
                val = il->SLOCATION[ix];
            }
            ix += 1;
        }
        fprintf(STDOUT, "first %d last %d val %d\n", first, ix - 1, val);
    }
    void dumpProctab(InterpLocal *il)
    {
        //         struct PROCTAB {
        //            enum STATUS {NEVERUSED, EMPTY, RESERVED, FULL} STATUS;
        //            float VIRTIME;
        //            float BRKTIME;
        //            float PROTIME;
        //            PROCPNT RUNPROC;
        //            int NUMPROC;
        //            float STARTTIME;
        //            BUSYPNT BUSYLIST;
        //            float SPEED;
        //        } PROCTAB[PMAX+1];
        int ix, pid;
        fprintf(STDOUT, "Processor Table\n");
        fprintf(STDOUT, "Indx Status    Virtime Brktime Protime  Rpid  Num Strtime   Speed\n");
        ix = 0;
        while (ix <= HIGHESTPROCESSOR && il->PROCTAB[ix].STATUS != PROCTAB::STATUS::NEVERUSED)
        {
            pid = (il->PROCTAB[ix].RUNPROC == nullptr) ? -1 : il->PROCTAB[ix].RUNPROC->PID;
            fprintf(STDOUT, "%4d %.9s %7.1f %7.1f %7.1f %5d %4d %7.1f %7.1f\n", ix,
                    status[il->PROCTAB[ix].STATUS],
                    il->PROCTAB[ix].VIRTIME,
                    il->PROCTAB[ix].BRKTIME,
                    il->PROCTAB[ix].PROTIME,
                    pid,
                    il->PROCTAB[ix].NUMPROC,
                    il->PROCTAB[ix].STARTTIME,
                    il->PROCTAB[ix].SPEED);
            ix += 1;
        }
    }
    void dumpActive(InterpLocal *il)
    {
        ACTIVEPROCESS *act, *acphead;
        acphead = il->ACPHEAD;
        act = acphead;
        do
        {
            dumpPDES(act->PDES);
            act = act->NEXT;
        }
        while (act != nullptr && act != acphead);
    }
    void dumpCTAB()
    {
        // struct CTABREC
        // {
            // TYPES ELTYP;
            // int ELREF, ELSIZE;
        // };
        int ix;
        fprintf(STDOUT, "Channel and Pointer Table\n");
        fprintf(STDOUT, "Indx ELTYP ELREF ELSIZE\n");
        ix = 0;
        while (ix <= C)
        {
            fprintf(STDOUT, "%4d %5s %5d %6d\n", ix,
                    types[CTAB[ix].ELTYP],
                    CTAB[ix].ELREF,
                    CTAB[ix].ELSIZE);
            ix += 1;
        }
    }

}
