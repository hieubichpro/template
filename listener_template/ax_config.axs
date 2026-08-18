function ListenerUI(mode_create)
{
    // Host selector
    let labelHost = form.create_label("Host & port (Bind):");
    let comboHostBind = form.create_combo();
    comboHostBind.setEnabled(mode_create)
    comboHostBind.clear();
    let addrs = ax.interfaces();
    for (let item of addrs) { comboHostBind.addItem(item); }

    // Port selector
    let spinPortBind = form.create_spin();
    spinPortBind.setRange(1, 65535);
    spinPortBind.setValue(8080);
    spinPortBind.setEnabled(mode_create)

    // Callback selector
    let labelCallback = form.create_label("Callback address:");
    let textCallback = form.create_textline();
    textCallback.setPlaceholder("192.168.1.1:8080");

    // API path selector
    let labelApiPath = form.create_label("API path:");
    let textApiPath = form.create_textline();
    textApiPath.setPlaceholder("/api/v2/query");

    // MALLEABLE PROFILE
    let labelProfile = form.create_label("Malleable Profile:");
    let profileSelector = form.create_selector_file();
    profileSelector.setPlaceholder("Select a .profile file");
    profileSelector.setEnabled(mode_create);


    let labelEncryptKey = form.create_label("Encryption key:");
    let textlineEncryptKey = form.create_textline(ax.random_string(32, "hex"));
    textlineEncryptKey.setEnabled(mode_create);
    let buttonEncryptKey = form.create_button("Generate");
    buttonEncryptKey.setEnabled(mode_create);

    form.connect(buttonEncryptKey, "clicked", function() { textlineEncryptKey.setText( ax.random_string(32, "hex") ); });

    // Build container
    let container = form.create_container();
    container.put("host_bind", comboHostBind);
    container.put("port_bind", spinPortBind);
    container.put("callback_address", textCallback);
    container.put("api_path", textApiPath);
    container.put("malleable_profile", profileSelector);
    container.put("encrypt_key", textlineEncryptKey);

    // Add layout and spacers
    let layout = form.create_gridlayout();
    let spacer1 = form.create_vspacer();
    let spacer2 = form.create_vspacer();

    // Add widgets to the layout
    layout.addWidget(spacer1, 0, 0, 1, 2);

    layout.addWidget(labelHost, 1, 0, 1, 2);
    layout.addWidget(comboHostBind, 2, 0, 1, 1);
    layout.addWidget(spinPortBind, 2, 1, 1, 1);

    layout.addWidget(labelCallback, 3, 0, 1, 2);
    layout.addWidget(textCallback, 4, 0, 1, 2);

    layout.addWidget(labelApiPath, 5, 0, 1, 2);
    layout.addWidget(textApiPath, 6, 0, 1, 2);

    layout.addWidget(labelProfile, 7, 0, 1, 2);
    layout.addWidget(profileSelector, 8, 0, 1, 2);

    layout.addWidget(labelEncryptKey,    9, 0, 1, 1);
    layout.addWidget(textlineEncryptKey, 9, 1, 1, 1);
    layout.addWidget(buttonEncryptKey,   9, 2, 1, 1);

    layout.addWidget(spacer2, 7, 0, 1, 2);

    let panel = form.create_panel();
    panel.setLayout(layout);

    return {
        ui_panel: panel,
        ui_container: container
    }
}
