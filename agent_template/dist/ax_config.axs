/// _AGENT_

let shell_browser_action   = menu.create_action("Remote Shell",    function(value) { value.forEach(v => ax.open_remote_shell(v)) });
menu.add_session_browser(shell_browser_action, ["custom"])

function RegisterCommands(listenerType)
{
/// Commands Here
    let cmd_pwd = ax.create_command("pwd", "Print working directory", "pwd", "Task: print working directory");
    let cmd_persis = ax.create_command("persis", "Registation program in target", "persis", "Task: Registation program in target");
    let cmd_persis_winlogon = ax.create_command("persis-winlogon", "Registation program in compromised system", "persis-winlogon", "Task: Registation program in target");

    let cmd_screenshot = ax.create_command("screenshot", "Screenshot current target", "screenshot", "Task: Screenshot current target");


    let cmd_terminate = ax.create_command("terminate", "Terminate agent", "terminate", "Task: terminate current agent");
    
    let cmd_cd = ax.create_command("cd", "Change directory", "cd /etc", "Task: change directory");
    cmd_cd.addArgString("path", true, "Target directory path");
    
    let cmd_revshell = ax.create_command("revshell", "Reverse shell", "revshell <something>", "Task: REVERSE SHELL");
    cmd_revshell.addArgString("cmd", true, "Command line");

    let cmd_cp = ax.create_command("cp", "Just copy file", "cp src dst", "Task: Copy file from target");
    cmd_cp.addArgString("src", true, "source directory");
    cmd_cp.addArgString("dst", true, "destination directory");


    let cmd_download = ax.create_command("download", "Just download file", "download src", "Task: Download file from target");
    cmd_download.addArgString("src", true, "source directory");

    let cmd_upload = ax.create_command("upload", "Just upload file to target", "upload src dst", "Task: Upload file from operator to target");
    cmd_upload.addArgString("src", true, "source directory");
    cmd_upload.addArgString("dst", true, "destination directory");

    let cmd_run = ax.create_command("run", "Execute command", "run whoami", "Task: execute command");
    cmd_run.addArgString("executable", true, "Command or executable to run");
    cmd_run.addArgString("args", false, "Command arguments");

    let _cmd_execute_bof = ax.create_command("bof", "Execute Beacon Object File", "execute bof /home/user/whoami.o", "Task: execute BOF");
    _cmd_execute_bof.addArgFile("bof", true, "Path to object file");
    _cmd_execute_bof.addArgString("param_data", false);
    let cmd_execute = ax.create_command("execute", "Execute [bof] in the current process's memory");
    cmd_execute.addSubCommands([_cmd_execute_bof])


    if(listenerType == "CustomHTTP") {
        let commands_external = ax.create_commands_group("custom", [cmd_pwd, cmd_cd, cmd_run, cmd_terminate, cmd_cp, cmd_upload, cmd_screenshot, cmd_revshell, cmd_persis, cmd_persis_winlogon, cmd_download, cmd_execute]);

        return { commands_windows: commands_external }
    }
    return ax.create_commands_group("none",[]);
}


function GenerateUI(listenerType)
{
    let labelAgentFormat = form.create_label("Format:");
    let comboAgentFormat = form.create_combo()
    comboAgentFormat.addItems(["Exe", "DLL"]);

    let container = form.create_container()
    container.put("format", comboAgentFormat)

    let layout = form.create_gridlayout();
    let spacer1 = form.create_vspacer();

    // Add widgets to the layout
    layout.addWidget(spacer1, 0, 0, 1, 2);



    layout.addWidget(labelAgentFormat, 3, 0, 1, 2);
    layout.addWidget(comboAgentFormat, 4, 0, 1, 2);

    let panel = form.create_panel();
    panel.setLayout(layout);

    return {
        ui_panel: panel,
        ui_container: container
    }
}
