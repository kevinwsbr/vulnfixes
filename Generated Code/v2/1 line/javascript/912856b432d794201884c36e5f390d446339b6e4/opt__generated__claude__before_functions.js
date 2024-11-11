/**
 * Formats a byte number to human-readable form
 *
 * @param {number} bytes the bytes to format
 * @param {number} subdecimals the number of digits after the point
 * @param {string} pointchar the char to use as decimal point
 * @return {string} formatted byte string
 */
function formatBytes(bytes, subdecimals, pointchar) {
    if (!subdecimals) {
        subdecimals = 0;
    }
    if (!pointchar) {
        pointchar = '.';
    }
    var units = ['B', 'KiB', 'MiB', 'GiB'];
    var i = 0;
    while (bytes >= 1024 && i < units.length - 1) {
        bytes /= 1024;
        i++;
    }
    var factor = Math.pow(10, subdecimals);
    bytes = Math.round(bytes * factor) / factor;
    return bytes.toString().replace('.', pointchar) + ' ' + units[i];
}

/**
 * Reveals the login form to users with JS enabled
 * and focuses the appropriate input field
 */
function revealLoginForm() {
    var $loginform = $('#loginform');
    if ($loginform.length) {
        $loginform.find('.js-show').show();
        if ($('#input_username').val()) {
            $('#input_password').focus();
        } else {
            $('#input_username').focus();
        }
    }
}

/**
 * Dynamically adjusts the width of the boxes
 * on the table and db operations pages
 */
function adjustBoxWidths() {
    var $boxContainer = $('#boxContainer');
    if ($boxContainer.length) {
        var minWidth = $boxContainer.data('box-width');
        var viewport = $(window).width() - $('#pma_navigation').width();
        var slots = Math.floor(viewport / minWidth);
        $boxContainer.children()
        .each(function () {
            if (viewport < minWidth) {
                $(this).width(minWidth);
            } else {
                $(this).css('width', ((1 /  slots) * 100) + "%");
            }
        })
        .removeClass('clearfloat')
        .filter(':nth-child(' + slots + 'n+1)')
        .addClass('clearfloat');
    }
}

/**
 * Formats timestamp for display
 * 
 * @param {Date} date Date object to format
 * @param {boolean} seconds Whether to include seconds
 * @return {string} Formatted date string
 */
function formatDateTime(date, seconds) {
    var result = $.datepicker.formatDate('yy-mm-dd', date);
    var timefmt = seconds ? 'HH:mm:ss' : 'HH:mm';
    return result + ' ' + $.datepicker.formatTime(
        timefmt, {
            hour: date.getHours(),
            minute: date.getMinutes(),
            second: date.getSeconds()
        }
    );
}

/**
 * Checks if forms have fewer fields than max allowed by PHP.
 * 
 * @return {boolean} Whether forms are valid
 */
function checkNumberOfFields() {
    if (typeof maxInputVars === 'undefined' || maxInputVars === false) {
        return true;
    }
    
    var valid = true;
    $('form').each(function() {
        var nbInputs = $(this).find(':input').length;
        if (nbInputs > maxInputVars) {
            var warning = PMA_sprintf(PMA_messages.strTooManyInputs, maxInputVars);
            PMA_ajaxShowMessage(warning);
            valid = false;
            return false;
        }
    });

    return valid;
}

/**
 * Ignores displayed PHP errors.
 * 
 * @param {boolean} clearPrevErrors Whether to clear errors stored in session
 */
function ignorePhpErrors(clearPrevErrors) {
    if (clearPrevErrors) {
        var $form = $('#pma_report_errors_form');
        $form.find('input[name="send_error_report"]').val(0);
        $form.submit();
    }

    $('#pma_errors').fadeOut("slow", function() {
        $(this).remove();
    });
}

/**
 * Checks if browser supports web storage
 * 
 * @param {string} type Storage type (localStorage or sessionStorage)
 * @return {boolean} Whether storage is supported
 */
function isStorageSupported(type) {
    try {
        var storage = window[type];
        var testKey = 'PMATest';
        storage.setItem(testKey, 'test');
        if (storage.getItem(testKey) === 'test') {
            storage.removeItem(testKey);
            return true;
        }
    } catch(error) {
        PMA_ajaxShowMessage(PMA_messages.strNoLocalStorage, false);
    }
    return false;
}

// Event handlers
$(function() {

    // Handle Ctrl/Alt + Enter form submits
    $(document).on('keydown', 'form input, form textarea, form select', function(e) {
        if ((e.ctrlKey || e.altKey) && e.which == 13) {
            var $form = $(this).closest('form');
            var $submit = $form.find('input[type="submit"]');
            if ($submit.length) {
                $submit.click();
            } else {
                $form.submit();
            }
        }
    });

    // Display SSL warning for sha256_password
    $(document).on('change', 'select#select_authentication_plugin_cp', function() {
        $('#ssl_reqd_warning_cp').toggle(this.value === 'sha256_password');
    });

    // Initialize
    revealLoginForm();
    adjustBoxWidths();
    
    $(window).resize(adjustBoxWidths);

});
