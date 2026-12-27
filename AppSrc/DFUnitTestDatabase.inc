// DFUnitTestDatabase.inc - the database login of the unit tests, written by DFUnitTestBuilder.
//
// It is #Included in the test program's cConnection object (oConnection in UnitTests.src). It logs in with the
// connections file named on the command line - dfconnid=<file>, which DFUnitTestBuilder passes when it runs the
// tests - and with no other file: never the application's own Data\DFConnId.ini, as the tests save, change and
// delete records. A failed login does not end the program, as cConnection's own AutoConnect would: the tests that
// need the database skip themselves, with DatabaseProblem as the reason:
//
//     If (DatabaseProblem(ghoConnection) <> "") Begin
//         Send Skip (DatabaseProblem(ghoConnection))
//         Procedure_Return
//     End
//
// Run in its window (no -c), it shows DataFlex's login dialog (DatabaseLoginDialog.dg) when the saved login fails;
// ticking "Remember" there saves the login in that connections file.
//
// dfunit-login-check=<file> on the command line: it logs in, writes what happened into <file> - "OK" or "FAILED"
// on the first line, then a line for each connection - and ends the program. DFUnitTestBuilder's Test connection
// button runs it so.

// Why the tests cannot use the database; "" once every connection of the file is logged in
Property String psDatabaseProblem "No connections file was named on the command line (dfconnid=<file>), so the tests did not log in to a database."
// What the login did, a line for each connection: for dfunit-login-check=<file>
Property String[] pasLoginLines
// True: the program logs in at its start, with every connection of the file - for tests of data dictionaries. False:
// it only takes note of the file (TestConnectionsFile), and a fixture logs in itself, for its own tests - DUF's SQL
// Server group makes a database of its own. The program's other tests then see no connection at all. Set it to False
// below the #Include line.
Property Boolean pbLoginAtStart True
// The connections file named on the command line, when it is there; "" when not
Property String psTestConnectionsFile ""

Function DatabaseProblem Returns String
    Function_Return (psDatabaseProblem(Self))
End_Function

Function TestConnectionsFile Returns String
    Function_Return (psTestConnectionsFile(Self))
End_Function

// The value of the command line argument that starts with sName ("dfunit-login-check="); "" when there is none
Function LoginArgument String sName Returns String
    Handle hoCommandLine
    Integer iArgument iCount
    String sArgument
    Get phoCommandLine of ghoApplication to hoCommandLine
    Get CountOfArgs of hoCommandLine to iCount
    For iArgument from 1 to iCount
        Get Argument of hoCommandLine iArgument to sArgument
        Move (Trim(sArgument)) to sArgument
        If (Lowercase(Left(sArgument, Length(sName))) = Lowercase(sName)) Begin
            Function_Return (Trim(Mid(sArgument, Length(sArgument), (Length(sName) + 1))))
        End
    Loop
    Function_Return ""
End_Function

// True when the command line has sFlag ("-c") as an argument of its own
Function HasLoginFlag String sFlag Returns Boolean
    Handle hoCommandLine
    Integer iArgument iCount
    Get phoCommandLine of ghoApplication to hoCommandLine
    Get CountOfArgs of hoCommandLine to iCount
    For iArgument from 1 to iCount
        If (Lowercase(Trim(Argument(hoCommandLine, iArgument))) = sFlag) Begin
            Function_Return True
        End
    Loop
    Function_Return False
End_Function

// Sent by cApplication once the workspace is open, before any test runs
Procedure AutoConnect
    tConnection[] Connections
    String[] asLines
    String sFile sCheck sProblem sError
    Integer iItem iError iChannel
    Boolean bOk bWindow

    Get ConnectionIniFromCmdLine to sFile
    Get LoginArgument "dfunit-login-check=" to sCheck
    // the login dialog only when someone is there to fill it in: the window, not -c, and not the check
    Move (HasLoginFlag(Self, "-c") = False and HasLoginFlag(Self, "--console") = False and sCheck = "") to bWindow
    Set pbLoginDialogRequired to bWindow
    Get psDatabaseProblem to sProblem

    If (sFile = "") Begin
        // no file named: no connections at all - not the application's Data\DFConnId.ini
        Set pbUseConnectionIni to False
    End
    Else If (DoesFileExist(sFile) = False) Begin
        Set pbUseConnectionIni to False
        Move ("The connections file " + sFile + " is not there, so the tests did not log in to a database.") to sProblem
    End
    Else If (pbLoginAtStart(Self) = False and sCheck = "") Begin
        // a fixture logs in itself: the file is not read now, so no other test sees a connection
        Set pbUseConnectionIni to False
        Set psTestConnectionsFile to sFile
        Move ("This test program does not log in at its start: a fixture that needs the database logs in itself, with " + sFile + ".") to sProblem
    End
    Else Begin
        Set psTestConnectionsFile to sFile
        Set psConnectionIni to sFile
        Get AddAllConnections to bOk
        Get ConnectionIDs to Connections
        If (bOk = False) Begin
            Move ("The connections in " + sFile + " could not be set up: " + psErrorText(Self)) to sProblem
        End
        Else If (SizeOfArray(Connections) = 0) Begin
            Move ("The connections file " + sFile + " has no connection in it, so the tests did not log in to a database.") to sProblem
        End
        Else Begin
            Move "" to sProblem
            For iItem from 0 to (SizeOfArray(Connections) - 1)
                Get LoginConnectionId Connections[iItem].sId to iError
                If (iError = 0) Begin
                    Move ("Connection ID " + Connections[iItem].sId + " (" + Connections[iItem].sString + "): logged in.") to asLines[SizeOfArray(asLines)]
                End
                Else Begin
                    // the error as one line: cConnection starts it "Connection Id=<id>.\n\n" - for a message box
                    Move (Replaces(Character(10), psErrorText(Self), " ")) to sError
                    Move (Replaces("\n", sError, " ")) to sError
                    If (Left(sError, Length("Connection Id=" + Connections[iItem].sId + ".")) = ("Connection Id=" + Connections[iItem].sId + ".")) Begin
                        Move (Mid(sError, Length(sError), (Length("Connection Id=" + Connections[iItem].sId + ".") + 1))) to sError
                    End
                    Move (Trim(sError)) to sError
                    Move ("Connection ID " + Connections[iItem].sId + " (" + Connections[iItem].sString + "): the login failed. " + sError) to asLines[SizeOfArray(asLines)]
                    If (sProblem = "") Begin
                        Move ("The login to connection ID " + Connections[iItem].sId + " in " + sFile + " failed, so the tests that need the database were skipped. " + sError) to sProblem
                    End
                End
            Loop
        End
    End
    Set psDatabaseProblem to sProblem
    Set pasLoginLines to asLines

    // Test connection: what happened, into the file named, and the program ends - no test runs
    If (sCheck <> "") Begin
        Move (Seq_New_Channel()) to iChannel
        If (iChannel >= 0) Begin
            Direct_Output channel iChannel sCheck
            Writeln channel iChannel (If((sProblem = ""), "OK", "FAILED"))
            If (sProblem <> "") Begin
                Writeln channel iChannel sProblem
            End
            For iItem from 0 to (SizeOfArray(asLines) - 1)
                Writeln channel iChannel asLines[iItem]
            Loop
            Close_Output channel iChannel
            Send Seq_Release_Channel iChannel
        End
        Abort
    End
End_Procedure
