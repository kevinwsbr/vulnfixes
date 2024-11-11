<?php
header('Content-type: text/javascript');
header('X-Content-Type-Options: nosniff');
?>

function fieldInfo(id) {
    alert(info[id]);
}

function testftp(form) {
    var data = {
        '-action': 'testftp',
        '-ftphost': form.ftp_host.value,
        '-ftpuser': form.ftp_username.value,
        '-ftppass': form.ftp_password.value,
        '-ftppath': form.ftp_path.value
    };
    
    postDataReturnText('installer.php', new URLSearchParams(data).toString(), function(result) {
        var resultDiv = document.getElementById('ftp-test-results');
        try {
            var results = JSON.parse(result);
            resultDiv.textContent = results.message;
        } catch (e) {
            resultDiv.textContent = 'Error parsing result';
        }
    });
}

function testdb(form) {
    var data = {
        '-action': 'testdb',
        '-dbname': form.database_name.options[form.database_name.selectedIndex].value,
        '-dbuser': form.mysql_user.value,
        '-dbpass': form.mysql_password.value
    };
    
    postDataReturnText('installer.php', new URLSearchParams(data).toString(), function(result) {
        var resultDiv = document.getElementById('db-test-results');
        try {
            var results = JSON.parse(result);
            resultDiv.textContent = results.message;
        } catch (e) {
            resultDiv.textContent = 'Error parsing result';
        }
    });
}

var listeners = {
    'database_name': {
        'onchange': function(fld) {
            var option = fld.options[fld.selectedIndex].value;
            document.getElementById('step2').style.display = option ? '' : 'none';
        }
    },
    'install_type': {
        'onchange': function(fld) {
            var option = fld.options[fld.selectedIndex].value;
            document.getElementById('step4').style.display = option === 'ftp_install' ? '' : 'none';
            document.getElementById('submitstep').style.display = option !== 'ftp_install' ? '' : 'none';
        }
    }
};
